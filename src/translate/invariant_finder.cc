#include "translate/invariant_finder.h"

#include "translate/common/timers.h"
#include "translate/invariants.h"
#include "translate/options.h"

#include <algorithm>
#include <cassert>
#include <deque>
#include <memory>
#include <optional>
#include <print>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace translate {

namespace {

/*
  Gives predicates, variables and objects numbers. The numbers of the
  predicates are in the order of their names, so that parts are ordered by
  the names of their predicates.
*/
class Names {
    std::vector<std::string> predicate_names;
    std::unordered_map<std::string, int> predicate_ids;
    std::unordered_map<std::string, int> name_ids;

public:
    explicit Names(std::vector<std::string> predicates)
    {
        std::ranges::sort(predicates);
        const auto [first, last] = std::ranges::unique(predicates);
        predicates.erase(first, last);
        std::erase(predicates, "=");
        predicate_names = std::move(predicates);
        for (std::size_t i = 0; i != predicate_names.size(); ++i) {
            predicate_ids.emplace(predicate_names[i], static_cast<int>(i));
        }
    }

    const std::string& get_predicate_name(int predicate) const
    {
        return predicate_names[static_cast<std::size_t>(predicate)];
    }

    std::optional<int> find_predicate(const std::string& name) const
    {
        const auto id = predicate_ids.find(name);
        if (id == predicate_ids.end()) {
            return std::nullopt;
        }
        return id->second;
    }

    int get_predicate(const std::string& name) const
    {
        if (name == "=") {
            return InvariantLiteral::EQUALITY;
        }
        return predicate_ids.at(name);
    }

    Term get_term(const std::string& name)
    {
        const auto [id, inserted] =
            name_ids.try_emplace(name, static_cast<int>(name_ids.size()));
        return name.starts_with('?') ? Term::variable(id->second)
                                     : Term::object(id->second);
    }

    InvariantLiteral compile_literal(const pddl::Literal& literal)
    {
        InvariantLiteral result{.predicate =
                                    get_predicate(literal.get_predicate()),
                                .negated = literal.is_negated(),
                                .args = {}};
        for (const std::string& arg : literal.get_args()) {
            result.args.push_back(get_term(arg));
        }
        return result;
    }

    // The literals of a literal or a conjunction.
    std::vector<InvariantLiteral> get_literals(const pddl::Condition& condition)
    {
        std::vector<InvariantLiteral> result;
        if (const auto* literal =
                dynamic_cast<const pddl::Literal*>(&condition)) {
            result.push_back(compile_literal(*literal));
        } else if (dynamic_cast<const pddl::Conjunction*>(&condition)) {
            for (const pddl::ConditionPtr& part : condition.get_parts()) {
                const auto* part_literal =
                    dynamic_cast<const pddl::Literal*>(part.get());
                if (!part_literal) {
                    throw std::logic_error(
                        "The invariant analysis needs literals.");
                }
                result.push_back(compile_literal(*part_literal));
            }
        }
        return result;
    }

    InvariantAction compile_action(const pddl::DeterminizedAction& action)
    {
        InvariantAction result;
        for (const pddl::TypedObject& parameter : action.parameters) {
            result.parameters.push_back(get_term(parameter.name));
        }
        result.precondition = get_literals(*action.precondition);
        for (const pddl::Effect& effect : action.effects) {
            InvariantEffect& compiled = result.effects.emplace_back(
                std::vector<Term>{},
                get_literals(*effect.condition),
                compile_literal(*effect.literal));
            for (const pddl::TypedObject& parameter : effect.parameters) {
                compiled.parameters.push_back(get_term(parameter.name));
            }
        }
        return result;
    }
};

/*
  The action with inequalities of the parameters in its precondition that
  have different arguments in all reachable instances, or nothing if there
  are none.
*/
std::optional<pddl::DeterminizedAction> add_inequality_preconds(
    const pddl::DeterminizedAction& action,
    const ActionParameters& reachable_action_params)
{
    if (action.parameters.size() < 2) {
        return std::nullopt;
    }
    std::vector<pddl::ConditionPtr> precond_parts{action.precondition};
    for (std::size_t pos1 = 0; pos1 != action.parameters.size(); ++pos1) {
        for (std::size_t pos2 = pos1 + 1; pos2 != action.parameters.size();
             ++pos2) {
            const bool equal = std::ranges::any_of(
                reachable_action_params,
                [&](const std::vector<std::string>& params) {
                    return params[pos1] == params[pos2];
                });
            if (!equal) {
                precond_parts.push_back(
                    std::make_shared<const pddl::NegatedAtom>(
                        "=",
                        std::vector{action.parameters[pos1].name,
                                    action.parameters[pos2].name}));
            }
        }
    }
    if (precond_parts.size() == 1) {
        return std::nullopt;
    }
    return pddl::DeterminizedAction(
        action.name,
        action.parameters,
        action.num_external_parameters,
        std::make_shared<const pddl::Conjunction>(std::move(precond_parts))
            ->simplified(),
        action.effects,
        action.weight);
}

// The actions of the balance checker, with their inequality preconditions.
BalanceChecker create_balance_checker(
    std::span<const pddl::DeterminizedAction> actions,
    std::span<const ActionParameters* const> reachable_action_params,
    Names& names)
{
    BalanceChecker result;
    for (std::size_t i = 0; i != actions.size(); ++i) {
        const std::optional<pddl::DeterminizedAction> inequal_action =
            add_inequality_preconds(actions[i], *reachable_action_params[i]);
        const pddl::DeterminizedAction& action =
            inequal_action ? *inequal_action : actions[i];

        // The heavy action duplicates the universal effects; its
        // constructor renames their quantified variables.
        std::vector<pddl::Effect> too_heavy_effects;
        bool create_heavy_act = false;
        for (const pddl::Effect& effect : action.effects) {
            too_heavy_effects.push_back(effect);
            if (!effect.parameters.empty()) {
                create_heavy_act = true;
                too_heavy_effects.push_back(effect);
            }
            if (!effect.literal->is_negated()) {
                const auto predicate = static_cast<std::size_t>(
                    names.get_predicate(effect.literal->get_predicate()));
                if (result.predicates_to_add_actions.size() <= predicate) {
                    result.predicates_to_add_actions.resize(predicate + 1);
                }
                std::vector<std::size_t>& add_actions =
                    result.predicates_to_add_actions[predicate];
                if (add_actions.empty() || add_actions.back() != i) {
                    add_actions.push_back(i);
                }
            }
        }

        result.actions.push_back(names.compile_action(action));
        if (create_heavy_act) {
            result.heavy_actions.push_back(names.compile_action(
                pddl::DeterminizedAction(
                    action.name,
                    action.parameters,
                    action.num_external_parameters,
                    action.precondition,
                    std::move(too_heavy_effects),
                    action.weight)));
        } else {
            result.heavy_actions.push_back(result.actions.back());
        }
    }
    result.marked.assign(actions.size(), false);
    return result;
}

// The candidates to start with.
std::vector<Invariant> get_initial_invariants(
    const pddl::Task& task,
    std::span<const pddl::DeterminizedAction> actions,
    const Names& names)
{
    std::unordered_set<std::string> fluent_names;
    for (const pddl::DeterminizedAction& action : actions) {
        for (const pddl::Effect& effect : action.effects) {
            fluent_names.insert(effect.literal->get_predicate());
        }
    }

    std::vector<Invariant> result;
    for (const pddl::Predicate& predicate : task.predicates) {
        if (!fluent_names.contains(predicate.name)) {
            continue;
        }
        const int id = names.get_predicate(predicate.name);
        const int arity = predicate.get_arity();
        std::vector<int> all_args;
        all_args.reserve(static_cast<std::size_t>(arity));
        for (int i = 0; i != arity; ++i) {
            all_args.push_back(i);
        }
        result.emplace_back(
            std::vector{InvariantPart{.predicate = id,
                                      .args = all_args,
                                      .omitted_pos = -1}});
        for (int omitted = 0; omitted != arity; ++omitted) {
            std::vector<int> inv_args(
                all_args.begin(),
                all_args.begin() + omitted);
            inv_args.push_back(COUNTED);
            inv_args.insert(
                inv_args.end(),
                all_args.begin() + omitted,
                all_args.end() - 1);
            result.emplace_back(
                std::vector{InvariantPart{.predicate = id,
                                          .args = std::move(inv_args),
                                          .omitted_pos = omitted}});
        }
    }
    return result;
}

// Refines the candidates until all are checked or the limits are hit.
std::vector<Invariant> find_invariants(
    const pddl::Task& task,
    std::span<const pddl::DeterminizedAction> actions,
    std::span<const ActionParameters* const> reachable_action_params,
    const Options& options,
    Names& names)
{
    const auto limit =
        static_cast<std::size_t>(options.invariant_generation_max_candidates);
    std::vector<Invariant> initial =
        get_initial_invariants(task, actions, names);
    if (initial.size() > limit) {
        initial.erase(
            initial.begin() + static_cast<std::ptrdiff_t>(limit),
            initial.end());
    }
    std::deque<Invariant> candidates(initial.begin(), initial.end());
    std::println("{} initial candidates", candidates.size());
    std::unordered_set<Invariant, InvariantHash> seen_candidates(
        initial.begin(),
        initial.end());

    BalanceChecker balance_checker =
        create_balance_checker(actions, reachable_action_params, names);

    const std::function<void(Invariant)> enqueue_func =
        [&](Invariant invariant) {
            if (seen_candidates.size() < limit &&
                !seen_candidates.contains(invariant)) {
                seen_candidates.insert(invariant);
                candidates.push_back(std::move(invariant));
            }
        };

    std::vector<Invariant> result;
    const common::Timer timer;
    while (!candidates.empty()) {
        const Invariant candidate = std::move(candidates.front());
        candidates.pop_front();
        if (timer.get_cpu_time() > options.invariant_generation_max_time) {
            std::println("Time limit reached, aborting invariant generation");
            break;
        }
        if (candidate.check_balance(balance_checker, enqueue_func)) {
            result.push_back(candidate);
        }
    }
    return result;
}

/*
  The groups of the invariants for each assignment of their parameters that
  holds exactly one atom of the initial state.
*/
std::vector<std::vector<pddl::AtomPtr>> useful_groups(
    const std::vector<Invariant>& invariants,
    const pddl::Task& task,
    const Names& names)
{
    std::unordered_map<int, std::vector<std::size_t>> predicate_to_invariants;
    for (std::size_t i = 0; i != invariants.size(); ++i) {
        for (const InvariantPart& part : invariants[i].get_parts()) {
            predicate_to_invariants[part.predicate].push_back(i);
        }
    }

    struct GroupKeyHash {
        std::size_t operator()(
            const std::pair<std::size_t, std::vector<std::string>>& key) const
        {
            std::size_t seed = std::hash<std::size_t>{}(key.first);
            for (const std::string& arg : key.second) {
                seed ^= std::hash<std::string>{}(arg) + 0x9e3779b97f4a7c15ULL +
                        (seed << 6) + (seed >> 2);
            }
            return seed;
        }
    };

    // The groups in the order of their first atoms, and whether a group
    // has more than one atom.
    std::vector<std::pair<std::size_t, std::vector<std::string>>>
        nonempty_groups;
    std::unordered_map<
        std::pair<std::size_t, std::vector<std::string>>,
        bool,
        GroupKeyHash>
        overcrowded;
    for (const pddl::InitElement& element : task.init) {
        const auto* atom = std::get_if<pddl::AtomPtr>(&element);
        if (!atom) {
            continue;
        }
        const std::optional<int> predicate =
            names.find_predicate((*atom)->get_predicate());
        if (!predicate) {
            continue;
        }
        const auto invariant_indices = predicate_to_invariants.find(*predicate);
        if (invariant_indices == predicate_to_invariants.end()) {
            continue;
        }
        for (const std::size_t index : invariant_indices->second) {
            const Invariant& invariant = invariants[index];
            const InvariantPart* part = invariant.find_part(*predicate);
            std::vector<std::string> parameters(
                static_cast<std::size_t>(invariant.arity()));
            for (std::size_t pos = 0; pos != part->args.size(); ++pos) {
                if (static_cast<int>(pos) != part->omitted_pos) {
                    parameters[static_cast<std::size_t>(part->args[pos])] =
                        (*atom)->get_args()[pos];
                }
            }
            std::pair<std::size_t, std::vector<std::string>> group_key(
                index,
                std::move(parameters));
            const auto [entry, inserted] =
                overcrowded.try_emplace(group_key, false);
            if (inserted) {
                nonempty_groups.push_back(std::move(group_key));
            } else {
                entry->second = true;
            }
        }
    }

    std::vector<std::vector<pddl::AtomPtr>> result;
    for (const auto& group_key : nonempty_groups) {
        if (overcrowded.at(group_key)) {
            continue;
        }
        const auto& [index, parameters] = group_key;
        const auto& parts = invariants[index].get_parts();
        std::vector<pddl::AtomPtr>& group = result.emplace_back();
        group.reserve(parts.size());
        for (const InvariantPart& part : parts) {
            std::vector<std::string> args;
            args.reserve(part.args.size());
            for (const int arg : part.args) {
                args.push_back(
                    arg == COUNTED ? "?X"
                                   : parameters[static_cast<std::size_t>(arg)]);
            }
            group.push_back(
                std::make_shared<const pddl::Atom>(
                    names.get_predicate_name(part.predicate),
                    std::move(args)));
        }
    }
    return result;
}

} // namespace

std::vector<std::vector<pddl::AtomPtr>> get_groups(
    const pddl::Task& task,
    std::span<const pddl::DeterminizedAction> actions,
    std::span<const ActionParameters* const> reachable_action_params,
    const Options& options)
{
    assert(actions.size() == reachable_action_params.size());
    std::vector<std::string> predicates;
    predicates.reserve(task.predicates.size());
    for (const pddl::Predicate& predicate : task.predicates) {
        predicates.push_back(predicate.name);
    }
    for (const pddl::DeterminizedAction& action : actions) {
        const auto add_predicates = [&](const pddl::Condition& condition) {
            if (const auto* literal =
                    dynamic_cast<const pddl::Literal*>(&condition)) {
                predicates.push_back(literal->get_predicate());
            }
            for (const pddl::ConditionPtr& part : condition.get_parts()) {
                if (const auto* literal =
                        dynamic_cast<const pddl::Literal*>(part.get())) {
                    predicates.push_back(literal->get_predicate());
                }
            }
        };
        add_predicates(*action.precondition);
        for (const pddl::Effect& effect : action.effects) {
            add_predicates(*effect.condition);
            predicates.push_back(effect.literal->get_predicate());
        }
    }
    Names names(std::move(predicates));

    std::vector<Invariant> invariants;
    {
        const common::Timing timing("Finding invariants", true);
        invariants = find_invariants(
            task,
            actions,
            reachable_action_params,
            options,
            names);
    }
    const common::Timing timing("Checking invariant weight");
    return useful_groups(invariants, task, names);
}

} // namespace translate
