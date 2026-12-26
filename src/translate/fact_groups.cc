#include "translate/fact_groups.h"

#include "translate/common/timers.h"
#include "translate/instantiation/instantiate.h"
#include "translate/invariant_finder.h"
#include "translate/options.h"

#include <algorithm>
#include <memory>
#include <optional>
#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>

using namespace std::string_view_literals;

namespace translate {

namespace {

// A group of atoms, given by their numbers.
using Group = std::vector<std::size_t>;

/*
  The atoms of the groups, numbered. The reachable atoms come first; the
  groups can also have atoms that are not reachable.
*/
class Facts {
    struct AtomHash {
        std::size_t operator()(const pddl::Atom* atom) const
        {
            return atom->get_hash();
        }
    };

    struct AtomEqual {
        bool operator()(const pddl::Atom* left, const pddl::Atom* right) const
        {
            return *left == *right;
        }
    };

    std::vector<pddl::AtomPtr> atoms;
    std::unordered_map<const pddl::Atom*, std::size_t, AtomHash, AtomEqual>
        numbers;
    std::size_t num_reachable;

public:
    explicit Facts(const std::vector<pddl::AtomPtr>& reachable_atoms)
        : atoms(reachable_atoms)
        , num_reachable(reachable_atoms.size())
    {
        for (std::size_t i = 0; i != atoms.size(); ++i) {
            numbers.emplace(atoms[i].get(), i);
        }
    }

    std::size_t get_num_reachable() const
    {
        return num_reachable;
    }

    const pddl::AtomPtr& get_atom(std::size_t fact) const
    {
        return atoms[fact];
    }

    // The number of the atom, which is added if it is new.
    std::size_t add(const pddl::AtomPtr& atom)
    {
        const auto [number, inserted] =
            numbers.try_emplace(atom.get(), atoms.size());
        if (inserted) {
            atoms.push_back(atom);
        }
        return number->second;
    }

    // Whether the atom is reachable.
    std::optional<std::size_t> find_reachable(const pddl::Atom& atom) const
    {
        const auto number = numbers.find(&atom);
        if (number == numbers.end() || number->second >= num_reachable) {
            return std::nullopt;
        }
        return number->second;
    }

    bool less(std::size_t left, std::size_t right) const
    {
        return *atoms[left] < *atoms[right];
    }

    std::vector<std::vector<pddl::AtomPtr>>
    get_atoms(const std::vector<Group>& groups) const
    {
        std::vector<std::vector<pddl::AtomPtr>> result;
        result.reserve(groups.size());
        for (const Group& group : groups) {
            std::vector<pddl::AtomPtr>& atom_group = result.emplace_back();
            atom_group.reserve(group.size());
            for (const std::size_t fact : group) {
                atom_group.push_back(atoms[fact]);
            }
        }
        return result;
    }
};

/*
  Replaces each atom with the counted argument '?X' by the reachable atoms
  with an object in its place.
*/
Group expand_group(
    const std::vector<pddl::AtomPtr>& group,
    const pddl::Task& task,
    Facts& facts)
{
    Group result;
    for (const pddl::AtomPtr& fact : group) {
        const std::vector<std::string>& args = fact->get_args();
        const auto pos = std::ranges::find(args, "?X");
        if (pos == args.end()) {
            result.push_back(facts.add(fact));
            continue;
        }
        std::vector<std::string> newargs = args;
        const auto index = static_cast<std::size_t>(pos - args.begin());
        for (const pddl::TypedObject& obj : task.objects) {
            newargs[index] = obj.name;
            const pddl::Atom atom(fact->get_predicate(), newargs);
            if (const auto number = facts.find_reachable(atom)) {
                result.push_back(*number);
            }
        }
    }
    return result;
}

// Sorts the atoms of each group and then the groups.
void sort_groups(std::vector<Group>& groups, const Facts& facts)
{
    const auto less = [&](std::size_t left, std::size_t right) {
        return facts.less(left, right);
    };
    for (Group& group : groups) {
        std::ranges::sort(group, less);
    }
    std::ranges::sort(groups, [&](const Group& left, const Group& right) {
        return std::ranges::lexicographical_compare(left, right, less);
    });
}

// The reachable atoms that no group has, sorted.
Group get_uncovered_facts(const std::vector<Group>& groups, const Facts& facts)
{
    std::vector<bool> covered(facts.get_num_reachable(), false);
    for (const Group& group : groups) {
        for (const std::size_t fact : group) {
            if (fact < covered.size()) {
                covered[fact] = true;
            }
        }
    }
    Group result;
    for (std::size_t fact = 0; fact != covered.size(); ++fact) {
        if (!covered[fact]) {
            result.push_back(fact);
        }
    }
    std::ranges::sort(result, [&](std::size_t left, std::size_t right) {
        return facts.less(left, right);
    });
    return result;
}

/*
  The groups by size, from which the largest is taken next. With the partial
  encoding, the atoms
  of a taken group are removed from the other groups.
*/
class GroupCoverQueue {
    std::vector<std::unordered_set<std::size_t>> groups;
    std::size_t max_size = 0;
    std::vector<std::vector<std::size_t>> groups_by_size;
    std::unordered_map<std::size_t, std::vector<std::size_t>> groups_by_fact;
    std::size_t top = 0;
    bool use_partial_encoding;

public:
    GroupCoverQueue(const std::vector<Group>& groups, bool use_partial_encoding)
        : use_partial_encoding(use_partial_encoding)
    {
        if (groups.empty()) {
            return;
        }
        for (const Group& group : groups) {
            this->groups.emplace_back(group.begin(), group.end());
            max_size = std::max(max_size, this->groups.back().size());
        }
        groups_by_size.resize(max_size + 1);
        for (std::size_t i = 0; i != this->groups.size(); ++i) {
            groups_by_size[this->groups[i].size()].push_back(i);
            for (const std::size_t fact : this->groups[i]) {
                groups_by_fact[fact].push_back(i);
            }
        }
        update_top();
    }

    explicit operator bool() const
    {
        return max_size > 1;
    }

    // The atoms of the largest group, in no particular order.
    Group pop()
    {
        Group result(groups[top].begin(), groups[top].end());
        if (use_partial_encoding) {
            for (const std::size_t fact : result) {
                for (const std::size_t group : groups_by_fact[fact]) {
                    groups[group].erase(fact);
                }
            }
        }
        update_top();
        return result;
    }

private:
    void update_top()
    {
        while (max_size > 1) {
            std::vector<std::size_t>& max_list = groups_by_size[max_size];
            while (!max_list.empty()) {
                const std::size_t candidate = max_list.back();
                max_list.pop_back();
                const std::size_t size = groups[candidate].size();
                if (size == max_size) {
                    top = candidate;
                    return;
                }
                groups_by_size[size].push_back(candidate);
            }
            --max_size;
        }
    }
};

// Takes the largest groups first and then each uncovered fact as a group.
std::vector<Group> choose_groups(
    const std::vector<Group>& groups,
    const Facts& facts,
    bool use_partial_encoding)
{
    GroupCoverQueue queue(groups, use_partial_encoding);
    std::vector<Group> result;
    while (queue) {
        result.push_back(queue.pop());
    }
    const Group uncovered_facts = get_uncovered_facts(result, facts);
    std::println("{} uncovered facts", uncovered_facts.size());
    for (const std::size_t fact : uncovered_facts) {
        result.push_back({fact});
    }
    return result;
}

// The value names of the variable of each group.
std::vector<std::vector<std::string>>
build_translation_key(const std::vector<std::vector<pddl::AtomPtr>>& groups)
{
    std::vector<std::vector<std::string>> group_keys;
    group_keys.reserve(groups.size());
    for (const std::vector<pddl::AtomPtr>& group : groups) {
        std::vector<std::string>& group_key = group_keys.emplace_back();
        group_key.reserve(group.size() + 1);
        for (const pddl::AtomPtr& fact : group) {
            group_key.push_back(fact->to_string());
        }
        if (group.size() == 1) {
            group_key.push_back(group.front()->negate_literal()->to_string());
        } else {
            group_key.emplace_back("<none of those>");
        }
    }
    return group_keys;
}

void dump_groups(
    std::ostream& out,
    const std::vector<std::vector<pddl::AtomPtr>>& groups)
{
    for (const std::vector<pddl::AtomPtr>& group : groups) {
        std::println(
            out,
            "[{}]",
            group | std::views::transform([](const pddl::AtomPtr& atom) {
                return atom->to_string();
            }) | std::views::join_with(", "sv) |
                std::ranges::to<std::string>());
    }
}

} // namespace

void FactGroups::dump(std::ostream& out) const
{
    std::println(out, "{} groups:", groups.size());
    dump_groups(out, groups);
    std::println(out, "{} mutex groups:", mutex_groups.size());
    dump_groups(out, mutex_groups);
    std::println(out, "translation key:");
    for (const std::vector<std::string>& key : translation_key) {
        std::println(
            out,
            "[{}]",
            key | std::views::join_with(", "sv) |
                std::ranges::to<std::string>());
    }
}

FactGroups compute_groups(
    const pddl::Task& task,
    const instantiation::InstantiatedTask& instantiated_task,
    const Options& options)
{
    static const ActionParameters NO_PARAMETERS;
    std::vector<const ActionParameters*> action_params(
        task.actions.size(),
        &NO_PARAMETERS);
    for (const auto& [index, params] :
         instantiated_task.reachable_action_parameters) {
        action_params[index] = &params;
    }
    std::vector<pddl::DeterminizedAction> determinization;
    std::vector<const ActionParameters*> det_action_params;
    for (std::size_t i = 0; i != task.actions.size(); ++i) {
        for (pddl::DeterminizedAction& action : task.actions[i].determinize()) {
            determinization.push_back(std::move(action));
            det_action_params.push_back(action_params[i]);
        }
    }

    const std::vector<std::vector<pddl::AtomPtr>> invariant_groups =
        get_groups(task, determinization, det_action_params, options);

    Facts facts(instantiated_task.fluent_facts);
    std::vector<Group> groups;
    {
        const common::Timing timing("Instantiating groups");
        for (const std::vector<pddl::AtomPtr>& group : invariant_groups) {
            groups.push_back(expand_group(group, task, facts));
        }
    }

    // Sort here already to get deterministic mutex groups.
    sort_groups(groups, facts);

    FactGroups result;
    {
        const common::Timing timing("Collecting mutex groups");
        std::vector<Group> mutex_groups = groups;
        for (const std::size_t fact : get_uncovered_facts(groups, facts)) {
            mutex_groups.push_back({fact});
        }
        result.mutex_groups = facts.get_atoms(mutex_groups);
    }
    {
        const common::Timing timing("Choosing groups", true);
        groups = choose_groups(groups, facts, options.use_partial_encoding);
    }
    sort_groups(groups, facts);
    result.groups = facts.get_atoms(groups);
    {
        const common::Timing timing("Building translation key");
        result.translation_key = build_translation_key(result.groups);
    }
    return result;
}

} // namespace translate
