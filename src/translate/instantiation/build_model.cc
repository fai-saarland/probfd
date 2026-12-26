#include "translate/instantiation/build_model.h"

#include "translate/common/timers.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <format>
#include <memory>
#include <print>
#include <ranges>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

using namespace std::string_view_literals;

namespace translate::instantiation {

namespace {

std::size_t hash_atom(std::span<const int> atom)
{
    std::size_t hash = atom.size();
    for (const int value : atom) {
        hash ^= static_cast<std::size_t>(value) + 0x9e3779b97f4a7c15ULL +
                (hash << 6) + (hash >> 2);
    }
    return hash;
}

std::string get_predicate_key(const DatalogPredicate& predicate)
{
    return std::format(
        "{}:{}:{}",
        static_cast<int>(predicate.kind),
        predicate.index,
        predicate.name);
}

} // namespace

std::size_t Model::AtomHash::operator()(std::size_t atom) const
{
    return hash_atom(
        std::span(
            model->atom_data.data() + model->atom_offsets[atom],
            model->atom_offsets[atom + 1] - model->atom_offsets[atom]));
}

std::size_t Model::AtomHash::operator()(std::span<const int> atom) const
{
    return hash_atom(atom);
}

bool Model::AtomEqual::operator()(std::size_t left, std::size_t right) const
{
    return left == right;
}

bool Model::AtomEqual::operator()(std::span<const int> left, std::size_t right)
    const
{
    const std::span<const int> right_atom(
        model->atom_data.data() + model->atom_offsets[right],
        model->atom_offsets[right + 1] - model->atom_offsets[right]);
    return std::ranges::equal(left, right_atom);
}

bool Model::AtomEqual::operator()(std::size_t left, std::span<const int> right)
    const
{
    return (*this)(right, left);
}

Model::Model()
    : atom_set(0, AtomHash{.model = this}, AtomEqual{.model = this})
{
}

int Model::add_predicate(const DatalogPredicate& predicate)
{
    const auto [it, inserted] = predicate_ids.try_emplace(
        get_predicate_key(predicate),
        static_cast<int>(predicates.size()));
    if (inserted) {
        predicates.push_back(predicate);
    }
    return it->second;
}

int Model::add_object(const std::string& object)
{
    const auto [it, inserted] =
        object_ids.try_emplace(object, static_cast<int>(objects.size()));
    if (inserted) {
        objects.push_back(object);
    }
    return it->second;
}

std::optional<int>
Model::find_predicate(const DatalogPredicate& predicate) const
{
    const auto it = predicate_ids.find(get_predicate_key(predicate));
    if (it == predicate_ids.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::optional<int> Model::find_object(const std::string& object) const
{
    const auto it = object_ids.find(object);
    if (it == object_ids.end()) {
        return std::nullopt;
    }
    return it->second;
}

const DatalogPredicate& Model::get_predicate(int predicate) const
{
    return predicates[static_cast<std::size_t>(predicate)];
}

const std::string& Model::get_object(int object) const
{
    return objects[static_cast<std::size_t>(object)];
}

bool Model::add_atom(std::span<const int> atom)
{
    if (atom_set.contains(atom)) {
        return false;
    }
    atom_data.insert(atom_data.end(), atom.begin(), atom.end());
    atom_offsets.push_back(atom_data.size());
    atom_set.insert(atom_offsets.size() - 2);
    return true;
}

std::optional<std::size_t> Model::find_atom(std::span<const int> atom) const
{
    const auto it = atom_set.find(atom);
    if (it == atom_set.end()) {
        return std::nullopt;
    }
    return *it;
}

std::size_t Model::size() const
{
    return atom_offsets.size() - 1;
}

int Model::get_atom_predicate(std::size_t atom) const
{
    return atom_data[atom_offsets[atom]];
}

std::span<const int> Model::get_atom_args(std::size_t atom) const
{
    return std::span(
        atom_data.data() + atom_offsets[atom] + 1,
        atom_offsets[atom + 1] - atom_offsets[atom] - 1);
}

std::string Model::atom_to_string(std::size_t atom) const
{
    return std::format(
        "Atom {}({})",
        get_predicate(get_atom_predicate(atom)).to_string(),
        get_atom_args(atom) | std::views::transform([&](int object) {
            return get_object(object);
        }) | std::views::join_with(", "sv) |
            std::ranges::to<std::string>());
}

namespace {

/*
  An argument of a condition of a rule, as variables_to_numbers makes it: a
  variable of the effect, given by its position in the effect, a constant
  or a variable that does not occur in the effect.
*/
struct ConditionArg {
    enum class Kind { VARIABLE, CONSTANT, FREE };
    Kind kind;
    int value = 0;
};

struct Condition {
    int predicate;
    std::vector<ConditionArg> args;
};

class Queue;

// A rule of the program with the variables of its effect numbered, as
// BuildRule.
class BuildRule {
protected:
    int effect_predicate;

    // The constants of the effect, and -1 for its variables.
    std::vector<int> effect_args;

    std::vector<Condition> conditions;

public:
    BuildRule(
        int effect_predicate,
        std::vector<int> effect_args,
        std::vector<Condition> conditions)
        : effect_predicate(effect_predicate)
        , effect_args(std::move(effect_args))
        , conditions(std::move(conditions))
    {
    }

    virtual ~BuildRule() = default;

    const std::vector<Condition>& get_conditions() const
    {
        return conditions;
    }

    virtual void update_index(std::size_t new_atom, std::size_t cond_index) = 0;

    virtual void fire(
        std::span<const int> new_atom_args,
        std::size_t cond_index,
        Queue& queue) = 0;

protected:
    // Writes the objects of the atom for the condition to the effect.
    void bind(
        std::vector<int>& args,
        std::span<const int> atom_args,
        std::size_t cond_index) const
    {
        const Condition& cond = conditions[cond_index];
        for (std::size_t i = 0; i != cond.args.size(); ++i) {
            if (cond.args[i].kind == ConditionArg::Kind::VARIABLE) {
                args[static_cast<std::size_t>(cond.args[i].value)] =
                    atom_args[i];
            }
        }
    }

    std::vector<int>
    prepare_effect(std::span<const int> new_atom_args, std::size_t cond_index)
        const
    {
        std::vector<int> args = effect_args;
        bind(args, new_atom_args, cond_index);
        return args;
    }
};

// The queue of atoms that compute_model processes, as Queue.
class Queue {
    Model& model;
    std::size_t queue_pos = 0;
    std::vector<int> buffer;

public:
    std::size_t num_pushes = 0;

    explicit Queue(Model& model)
        : model(model)
    {
    }

    bool empty() const
    {
        return queue_pos == model.size();
    }

    void push(int predicate, std::span<const int> args)
    {
        ++num_pushes;
        buffer.clear();
        buffer.push_back(predicate);
        buffer.insert(buffer.end(), args.begin(), args.end());
        model.add_atom(buffer);
    }

    std::size_t pop()
    {
        return queue_pos++;
    }
};

class JoinRule : public BuildRule {
    std::array<std::vector<std::size_t>, 2> common_var_positions;

    struct KeyHash {
        std::size_t operator()(const std::vector<int>& key) const
        {
            return hash_atom(key);
        }
    };

    std::array<
        std::unordered_map<std::vector<int>, std::vector<std::size_t>, KeyHash>,
        2>
        atoms_by_key;

    const Model& model;

public:
    JoinRule(
        int effect_predicate,
        std::vector<int> effect_args,
        std::vector<Condition> conditions,
        const Model& model)
        : BuildRule(
              effect_predicate,
              std::move(effect_args),
              std::move(conditions))
        , model(model)
    {
        assert(this->conditions.size() == 2);
        std::array<std::set<int>, 2> vars;
        for (std::size_t i = 0; i != 2; ++i) {
            for (const ConditionArg& arg : this->conditions[i].args) {
                if (arg.kind == ConditionArg::Kind::VARIABLE) {
                    vars[i].insert(arg.value);
                }
            }
        }
        for (const int var : vars[0]) {
            if (!vars[1].contains(var)) {
                continue;
            }
            for (std::size_t i = 0; i != 2; ++i) {
                const auto& args = this->conditions[i].args;
                const auto position =
                    std::ranges::find_if(args, [&](const ConditionArg& arg) {
                        return arg.kind == ConditionArg::Kind::VARIABLE &&
                               arg.value == var;
                    });
                common_var_positions[i].push_back(
                    static_cast<std::size_t>(position - args.begin()));
            }
        }
    }

    void update_index(std::size_t new_atom, std::size_t cond_index) override
    {
        atoms_by_key[cond_index]
                    [get_key(model.get_atom_args(new_atom), cond_index)]
                        .push_back(new_atom);
    }

    void fire(
        std::span<const int> new_atom_args,
        std::size_t cond_index,
        Queue& queue) override
    {
        std::vector<int> args = prepare_effect(new_atom_args, cond_index);
        const std::size_t other_cond_index = 1 - cond_index;
        const auto& other_atoms = atoms_by_key[other_cond_index];
        const auto atoms = other_atoms.find(get_key(new_atom_args, cond_index));
        if (atoms == other_atoms.end()) {
            return;
        }
        for (const std::size_t atom : atoms->second) {
            bind(args, model.get_atom_args(atom), other_cond_index);
            queue.push(effect_predicate, args);
        }
    }

private:
    std::vector<int>
    get_key(std::span<const int> atom_args, std::size_t cond_index) const
    {
        std::vector<int> key;
        key.reserve(common_var_positions[cond_index].size());
        for (const std::size_t position : common_var_positions[cond_index]) {
            key.push_back(atom_args[position]);
        }
        return key;
    }
};

class ProductRule : public BuildRule {
    std::vector<std::vector<std::size_t>> atoms_by_index;
    std::size_t empty_atom_list_no;
    const Model& model;

public:
    ProductRule(
        int effect_predicate,
        std::vector<int> effect_args,
        std::vector<Condition> conditions,
        const Model& model)
        : BuildRule(
              effect_predicate,
              std::move(effect_args),
              std::move(conditions))
        , atoms_by_index(this->conditions.size())
        , empty_atom_list_no(this->conditions.size())
        , model(model)
    {
        assert(this->conditions.size() >= 2);
    }

    void update_index(std::size_t new_atom, std::size_t cond_index) override
    {
        std::vector<std::size_t>& atom_list = atoms_by_index[cond_index];
        if (atom_list.empty()) {
            --empty_atom_list_no;
        }
        atom_list.push_back(new_atom);
    }

    void fire(
        std::span<const int> new_atom_args,
        std::size_t cond_index,
        Queue& queue) override
    {
        if (empty_atom_list_no != 0) {
            return;
        }

        // The other conditions, whose atoms are combined as by
        // itertools.product, the last one varying fastest.
        std::vector<std::size_t> factors;
        factors.reserve(conditions.size() - 1);
        for (std::size_t pos = 0; pos != conditions.size(); ++pos) {
            if (pos != cond_index) {
                factors.push_back(pos);
            }
        }

        std::vector<int> args = prepare_effect(new_atom_args, cond_index);
        std::vector<std::size_t> indices(factors.size(), 0);
        for (;;) {
            for (std::size_t i = 0; i != factors.size(); ++i) {
                const std::size_t atom = atoms_by_index[factors[i]][indices[i]];
                bind(args, model.get_atom_args(atom), factors[i]);
            }
            queue.push(effect_predicate, args);

            std::size_t position = factors.size();
            while (position != 0 &&
                   ++indices[position - 1] ==
                       atoms_by_index[factors[position - 1]].size()) {
                indices[position - 1] = 0;
                --position;
            }
            if (position == 0) {
                break;
            }
        }
    }
};

class ProjectRule : public BuildRule {
public:
    using BuildRule::BuildRule;

    void update_index(std::size_t, std::size_t) override
    {
    }

    void fire(
        std::span<const int> new_atom_args,
        std::size_t cond_index,
        Queue& queue) override
    {
        queue.push(effect_predicate, prepare_effect(new_atom_args, cond_index));
    }
};

// A condition of a rule that an atom may match.
struct Match {
    BuildRule* rule;
    std::size_t cond_index;
};

/*
  The tree of the unifier, which finds the conditions with the constants of
  an atom, as LeafGenerator and MatchGenerator.
*/
class Generator {
public:
    std::vector<Match> matches;

    virtual ~Generator() = default;

    virtual void
    generate(std::span<const int> args, std::vector<Match>& result) const = 0;
};

using GeneratorPtr = std::unique_ptr<Generator>;

// The constants of a condition: their positions and objects.
using ConstantArgs = std::span<const std::pair<std::size_t, int>>;

class LeafGenerator : public Generator {
public:
    void
    generate(std::span<const int>, std::vector<Match>& result) const override
    {
        result.insert(result.end(), matches.begin(), matches.end());
    }
};

class MatchGenerator : public Generator {
public:
    std::size_t index;
    std::unordered_map<int, GeneratorPtr> match_generator;
    GeneratorPtr next;

    MatchGenerator(std::size_t index, GeneratorPtr next)
        : index(index)
        , next(std::move(next))
    {
    }

    void generate(std::span<const int> args, std::vector<Match>& result)
        const override
    {
        result.insert(result.end(), matches.begin(), matches.end());
        const auto generator = match_generator.find(args[index]);
        if (generator != match_generator.end()) {
            generator->second->generate(args, result);
        }
        next->generate(args, result);
    }
};

// Inserts the condition into the tree and returns the new root, as _insert.
GeneratorPtr insert(GeneratorPtr root, ConstantArgs args, Match value)
{
    if (args.empty()) {
        root->matches.push_back(value);
        return root;
    }

    auto* match = dynamic_cast<MatchGenerator*>(root.get());
    if (!match) {
        GeneratorPtr new_root = std::make_unique<LeafGenerator>();
        new_root->matches.push_back(value);
        for (const auto& [arg_index, arg] : std::views::reverse(args)) {
            auto generator = std::make_unique<MatchGenerator>(
                arg_index,
                std::make_unique<LeafGenerator>());
            generator->match_generator.emplace(arg, std::move(new_root));
            new_root = std::move(generator);
        }
        new_root->matches = std::move(root->matches);
        return new_root;
    }

    const auto& [arg_index, arg] = args.front();
    if (match->index < arg_index) {
        match->next = insert(std::move(match->next), args, value);
        return root;
    }
    if (match->index > arg_index) {
        auto new_parent =
            std::make_unique<MatchGenerator>(arg_index, std::move(root));
        new_parent->match_generator.emplace(
            arg,
            insert(std::make_unique<LeafGenerator>(), args.subspan(1), value));
        return new_parent;
    }
    GeneratorPtr& branch_generator = match->match_generator[arg];
    if (!branch_generator) {
        branch_generator = std::make_unique<LeafGenerator>();
    }
    branch_generator =
        insert(std::move(branch_generator), args.subspan(1), value);
    return root;
}

class Unifier {
    // The root of the tree of each predicate, or nullptr.
    std::vector<GeneratorPtr> predicate_to_rule_generator;

public:
    explicit Unifier(const std::vector<std::unique_ptr<BuildRule>>& rules)
    {
        for (const auto& rule : rules) {
            const auto& conditions = rule->get_conditions();
            for (std::size_t i = 0; i != conditions.size(); ++i) {
                insert_condition(*rule, i);
            }
        }
    }

    void
    unify(int predicate, std::span<const int> args, std::vector<Match>& result)
        const
    {
        result.clear();
        const auto p = static_cast<std::size_t>(predicate);
        if (p < predicate_to_rule_generator.size() &&
            predicate_to_rule_generator[p]) {
            predicate_to_rule_generator[p]->generate(args, result);
        }
    }

private:
    void insert_condition(BuildRule& rule, std::size_t cond_index)
    {
        const Condition& condition = rule.get_conditions()[cond_index];
        const auto p = static_cast<std::size_t>(condition.predicate);
        if (predicate_to_rule_generator.size() <= p) {
            predicate_to_rule_generator.resize(p + 1);
        }
        GeneratorPtr& root = predicate_to_rule_generator[p];
        if (!root) {
            root = std::make_unique<LeafGenerator>();
        }
        std::vector<std::pair<std::size_t, int>> constant_arguments;
        for (std::size_t i = 0; i != condition.args.size(); ++i) {
            if (condition.args[i].kind == ConditionArg::Kind::CONSTANT) {
                constant_arguments.emplace_back(i, condition.args[i].value);
            }
        }
        root = insert(
            std::move(root),
            constant_arguments,
            {.rule = &rule, .cond_index = cond_index});
    }
};

// Converts the rules, numbering the variables of the effects, as
// convert_rules and variables_to_numbers.
std::vector<std::unique_ptr<BuildRule>>
convert_rules(const PrologProgram& prog, Model& model)
{
    std::vector<std::unique_ptr<BuildRule>> result;
    result.reserve(prog.rules.size());
    for (const Rule& rule : prog.rules) {
        std::unordered_map<std::string, int> rename_map;
        std::vector<int> effect_args;
        effect_args.reserve(rule.effect.args.size());
        for (std::size_t i = 0; i != rule.effect.args.size(); ++i) {
            const std::string& arg = rule.effect.args[i];
            if (is_variable(arg)) {
                rename_map.insert_or_assign(arg, static_cast<int>(i));
                effect_args.push_back(-1);
            } else {
                effect_args.push_back(model.add_object(arg));
            }
        }

        std::vector<Condition> conditions;
        conditions.reserve(rule.conditions.size());
        for (const DatalogAtom& cond : rule.conditions) {
            Condition condition{.predicate =
                                    model.add_predicate(cond.predicate),
                                .args = {}};
            condition.args.reserve(cond.args.size());
            for (const std::string& arg : cond.args) {
                if (const auto var = rename_map.find(arg);
                    var != rename_map.end()) {
                    condition.args.push_back(
                        {.kind = ConditionArg::Kind::VARIABLE,
                         .value = var->second});
                } else if (is_variable(arg)) {
                    condition.args.push_back(
                        {.kind = ConditionArg::Kind::FREE});
                } else {
                    condition.args.push_back(
                        {.kind = ConditionArg::Kind::CONSTANT,
                         .value = model.add_object(arg)});
                }
            }
            conditions.push_back(std::move(condition));
        }

        const int effect_predicate = model.add_predicate(rule.effect.predicate);
        switch (rule.type) {
        case RuleType::JOIN:
            result.push_back(
                std::make_unique<JoinRule>(
                    effect_predicate,
                    std::move(effect_args),
                    std::move(conditions),
                    model));
            break;
        case RuleType::PRODUCT:
            result.push_back(
                std::make_unique<ProductRule>(
                    effect_predicate,
                    std::move(effect_args),
                    std::move(conditions),
                    model));
            break;
        case RuleType::PROJECT:
            assert(conditions.size() == 1);
            result.push_back(
                std::make_unique<ProjectRule>(
                    effect_predicate,
                    std::move(effect_args),
                    std::move(conditions)));
            break;
        case RuleType::NONE: assert(false && "rule without type");
        }
    }
    return result;
}

} // namespace

void compute_model(const PrologProgram& prog, Model& model)
{
    std::vector<std::unique_ptr<BuildRule>> rules;
    std::optional<Unifier> unifier;
    {
        const common::Timing timing("Preparing model");
        rules = convert_rules(prog, model);
        unifier.emplace(rules);

        std::vector<const DatalogAtom*> fact_atoms;
        fact_atoms.reserve(prog.facts.size());
        for (const DatalogAtom& fact : prog.facts) {
            fact_atoms.push_back(&fact);
        }
        std::ranges::stable_sort(
            fact_atoms,
            [](const auto* left, const auto* right) { return *left < *right; });
        std::vector<int> atom;
        for (const DatalogAtom* fact : fact_atoms) {
            atom.clear();
            atom.push_back(model.add_predicate(fact->predicate));
            for (const std::string& arg : fact->args) {
                atom.push_back(model.add_object(arg));
            }
            model.add_atom(atom);
        }
    }

    std::println("Generated {} rules.", rules.size());
    Queue queue(model);
    queue.num_pushes = model.size();
    std::size_t relevant_atoms = 0;
    std::size_t auxiliary_atoms = 0;
    {
        const common::Timing timing("Computing model");
        std::vector<Match> matches;
        std::vector<int> args;
        while (!queue.empty()) {
            const std::size_t next_atom = queue.pop();
            const int predicate = model.get_atom_predicate(next_atom);
            const DatalogPredicate& pred = model.get_predicate(predicate);
            if (pred.kind == DatalogPredicate::Kind::NAME &&
                pred.name.contains('$')) {
                ++auxiliary_atoms;
            } else {
                ++relevant_atoms;
            }
            // A copy, because new atoms may move the atoms of the model.
            const std::span<const int> atom_args =
                model.get_atom_args(next_atom);
            args.assign(atom_args.begin(), atom_args.end());
            unifier->unify(predicate, args, matches);
            for (const auto& [rule, cond_index] : matches) {
                rule->update_index(next_atom, cond_index);
                rule->fire(args, cond_index, queue);
            }
        }
    }
    std::println("{} relevant atoms", relevant_atoms);
    std::println("{} auxiliary atoms", auxiliary_atoms);
    std::println("{} final queue length", model.size());
    std::println("{} total queue pushes", queue.num_pushes);
}

} // namespace translate::instantiation
