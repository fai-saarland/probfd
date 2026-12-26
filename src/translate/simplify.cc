#include "translate/simplify.h"

#include "translate/sas_tasks.h"

#include <algorithm>
#include <cassert>
#include <optional>
#include <print>
#include <string>
#include <utility>
#include <vector>

namespace translate {

namespace {

/*
  The values that are reachable from the initial value in the domain
  transition graph of each variable.
*/
class DomainTransitionGraphs {
    // The successors of each value of each variable.
    std::vector<std::vector<std::vector<int>>> arcs;

    /*
      The values of each variable that a transition from every other value
      reaches. They are always reachable: either they are the initial value
      or the initial value has an arc to them.
    */
    std::vector<std::vector<bool>> reached_from_all;

    const std::vector<int>& sizes;

    void add_arc(int var, int pre_spec, int post)
    {
        const auto variable = static_cast<std::size_t>(var);
        if (pre_spec == -1) {
            reached_from_all[variable][static_cast<std::size_t>(post)] = true;
        } else {
            arcs[variable][static_cast<std::size_t>(pre_spec)].push_back(post);
        }
    }

    /*
      The combined condition on the variable of the precondition and the
      effect condition: -1 if there is none, the value if there is a unique
      one, and nothing if they contradict each other.
    */
    static std::optional<int> get_effective_pre(
        int var,
        const std::vector<FactPair>& precondition,
        const std::vector<FactPair>& effect_condition)
    {
        int result = -1;
        for (const auto& [pre_var, pre_val] : precondition) {
            if (pre_var == var) {
                result = pre_val;
            }
        }
        for (const auto& [cond_var, cond_val] : effect_condition) {
            if (cond_var == var) {
                if (result == -1) {
                    result = cond_val;
                } else if (cond_val != result) {
                    return std::nullopt;
                }
            }
        }
        return result;
    }

public:
    explicit DomainTransitionGraphs(const SASTask& task)
        : sizes(task.variables.ranges)
    {
        for (const int size : sizes) {
            const auto values = static_cast<std::size_t>(size);
            arcs.emplace_back(values);
            reached_from_all.emplace_back(values, false);
        }
        for (const SASOperator& op : task.operators) {
            for (const SASOutcome& outcome : op.outcomes) {
                for (const SASEffect& effect : outcome.cond_eff) {
                    const auto [var, post] = effect.fact;
                    const std::optional<int> effective_pre = get_effective_pre(
                        var,
                        op.precondition,
                        effect.condition);
                    if (effective_pre) {
                        add_arc(var, *effective_pre, post);
                    }
                }
            }
        }
        for (const SASAxiom& axiom : task.axioms) {
            add_arc(axiom.effect.var, -1, axiom.effect.value);
        }
    }

    // Whether each value of the variable is reachable from the value.
    std::vector<bool> reachable(int var, int init) const
    {
        const auto variable = static_cast<std::size_t>(var);
        std::vector<bool> result = reached_from_all[variable];
        result[static_cast<std::size_t>(init)] = true;
        std::vector<int> queue;
        for (std::size_t value = 0; value != result.size(); ++value) {
            if (result[value]) {
                queue.push_back(static_cast<int>(value));
            }
        }
        while (!queue.empty()) {
            const int node = queue.back();
            queue.pop_back();
            for (const int successor :
                 arcs[variable][static_cast<std::size_t>(node)]) {
                if (!result[static_cast<std::size_t>(successor)]) {
                    result[static_cast<std::size_t>(successor)] = true;
                    queue.push_back(successor);
                }
            }
        }
        return result;
    }
};

// The new value of a fact that is always false or always true.
constexpr int ALWAYS_FALSE = -1;
constexpr int ALWAYS_TRUE = -2;

// The new variable of a removed variable.
constexpr int REMOVED = -1;

// The renaming of the variables and values.
class VarValueRenaming {
    // The new number of each variable, or REMOVED.
    std::vector<int> new_var_nos;

    // The new value of each value of each variable.
    std::vector<std::vector<int>> new_values;

    // The size of each new variable.
    std::vector<int> new_sizes;

public:
    int num_removed_values = 0;

    void register_variable(int init_value, const std::vector<bool>& new_domain)
    {
        assert(new_domain[static_cast<std::size_t>(init_value)]);
        const auto old_domain_size = static_cast<int>(new_domain.size());
        const auto new_size =
            static_cast<int>(std::ranges::count(new_domain, true));
        if (new_size == 1) {
            // Remove the variable completely.
            std::vector<int>& values =
                new_values.emplace_back(new_domain.size(), ALWAYS_FALSE);
            values[static_cast<std::size_t>(init_value)] = ALWAYS_TRUE;
            new_var_nos.push_back(REMOVED);
            num_removed_values += old_domain_size;
        } else {
            std::vector<int>& values = new_values.emplace_back();
            int new_value = 0;
            for (const bool reachable : new_domain) {
                if (reachable) {
                    values.push_back(new_value++);
                } else {
                    ++num_removed_values;
                    values.push_back(ALWAYS_FALSE);
                }
            }
            new_var_nos.push_back(static_cast<int>(new_sizes.size()));
            new_sizes.push_back(new_size);
        }
    }

    SimplificationResult
    apply_to_task(SASTask& task, bool filter_unimportant_ops) const
    {
        apply_to_variables(task.variables);
        apply_to_mutexes(task.mutexes);
        apply_to_init(task.init);
        if (!convert_pairs(task.goal.pairs)) {
            return SimplificationResult::IMPOSSIBLE;
        }
        if (task.goal.pairs.empty()) {
            /*
              A task without goals is not well-formed, so the caller
              replaces it by a trivially solvable task.
            */
            return SimplificationResult::TRIVIALLY_SOLVABLE;
        }
        apply_to_operators(task.operators, filter_unimportant_ops);
        apply_to_axioms(task.axioms);
        return SimplificationResult::SIMPLIFIED;
    }

private:
    FactPair translate_pair(const FactPair& fact) const
    {
        const auto var = static_cast<std::size_t>(fact.var);
        return {.var = new_var_nos[var],
                .value = new_values[var][static_cast<std::size_t>(fact.value)]};
    }

    /*
      Renames the facts and drops those that are always true. Returns false
      and leaves the facts unchanged if one of them is always false.
    */
    bool convert_pairs(std::vector<FactPair>& pairs) const
    {
        std::vector<FactPair> new_pairs;
        for (const FactPair& pair : pairs) {
            const FactPair new_pair = translate_pair(pair);
            if (new_pair.value == ALWAYS_FALSE) {
                return false;
            }
            if (new_pair.value != ALWAYS_TRUE) {
                assert(new_pair.var != REMOVED);
                new_pairs.push_back(new_pair);
            }
        }
        pairs = std::move(new_pairs);
        return true;
    }

    void apply_to_variables(SASVariables& variables) const
    {
        std::vector<int> new_axiom_layers(new_sizes.size());
        std::vector<std::vector<std::string>> new_value_names;
        new_value_names.reserve(new_sizes.size());
        for (const int size : new_sizes) {
            new_value_names.emplace_back(static_cast<std::size_t>(size));
        }
        for (std::size_t var = 0; var != new_var_nos.size(); ++var) {
            const int new_var = new_var_nos[var];
            if (new_var == REMOVED) {
                continue;
            }
            const auto new_variable = static_cast<std::size_t>(new_var);
            new_axiom_layers[new_variable] = variables.axiom_layers[var];
            std::vector<std::string>& value_names = variables.value_names[var];
            for (std::size_t value = 0; value != value_names.size(); ++value) {
                const int new_value = new_values[var][value];
                if (new_value >= 0) {
                    new_value_names[new_variable]
                                   [static_cast<std::size_t>(new_value)] =
                                       std::move(value_names[value]);
                }
            }
        }
        variables.ranges = new_sizes;
        variables.axiom_layers = std::move(new_axiom_layers);
        variables.value_names = std::move(new_value_names);
    }

    void apply_to_mutexes(std::vector<SASMutexGroup>& mutexes) const
    {
        std::vector<SASMutexGroup> new_mutexes;
        for (SASMutexGroup& mutex : mutexes) {
            std::vector<FactPair> new_facts;
            for (const FactPair& fact : mutex.facts) {
                const FactPair new_fact = translate_pair(fact);
                if (new_fact.value >= 0) {
                    new_facts.push_back(new_fact);
                }
            }
            if (new_facts.size() >= 2) {
                mutex.facts = std::move(new_facts);
                new_mutexes.push_back(std::move(mutex));
            }
        }
        mutexes = std::move(new_mutexes);
    }

    void apply_to_init(SASInit& init) const
    {
        std::vector<FactPair> init_pairs;
        init_pairs.reserve(init.values.size());
        for (std::size_t var = 0; var != init.values.size(); ++var) {
            init_pairs.emplace_back(static_cast<int>(var), init.values[var]);
        }
        [[maybe_unused]]
        const bool possible = convert_pairs(init_pairs);
        assert(possible && "Initial state impossible? Inconceivable!");
        std::vector<int> new_values(new_sizes.size(), -1);
        for (const auto& [new_var, new_value] : init_pairs) {
            new_values[static_cast<std::size_t>(new_var)] = new_value;
        }
        assert(!std::ranges::contains(new_values, -1));
        init.values = std::move(new_values);
    }

    void apply_to_operators(
        std::vector<SASOperator>& operators,
        bool filter_unimportant_ops) const
    {
        std::vector<SASOperator> new_operators;
        int num_removed = 0;
        for (const SASOperator& op : operators) {
            if (std::optional<SASOperator> new_op =
                    translate_operator(op, filter_unimportant_ops)) {
                new_operators.push_back(std::move(*new_op));
            } else {
                ++num_removed;
            }
        }
        std::println("{} operators removed", num_removed);
        operators = std::move(new_operators);
    }

    void apply_to_axioms(std::vector<SASAxiom>& axioms) const
    {
        std::vector<SASAxiom> new_axioms;
        int num_removed = 0;
        for (SASAxiom& axiom : axioms) {
            if (apply_to_axiom(axiom)) {
                new_axioms.push_back(std::move(axiom));
            } else {
                ++num_removed;
            }
        }
        std::println("{} axioms removed", num_removed);
        axioms = std::move(new_axioms);
    }

    /*
      The operator with the renaming applied, or nothing if it is never
      applicable or, with filter_unimportant_ops, if an outcome has no
      effect.
    */
    std::optional<SASOperator>
    translate_operator(const SASOperator& op, bool filter_unimportant_ops) const
    {
        std::vector<FactPair> precondition = op.precondition;
        if (!convert_pairs(precondition)) {
            return std::nullopt;
        }

        std::vector<SASOutcome> new_outcomes;
        new_outcomes.reserve(op.outcomes.size());
        for (const SASOutcome& outcome : op.outcomes) {
            std::vector<SASEffect> new_cond_eff;
            for (const SASEffect& effect : outcome.cond_eff) {
                if (std::optional<SASEffect> new_effect =
                        translate_cond_eff(effect, precondition)) {
                    new_cond_eff.push_back(std::move(*new_effect));
                }
            }
            if (filter_unimportant_ops && new_cond_eff.empty()) {
                // The operator has no effect.
                return std::nullopt;
            }
            new_outcomes.emplace_back(
                outcome.probability,
                std::move(new_cond_eff));
        }
        return SASOperator(
            op.name,
            std::move(precondition),
            std::move(new_outcomes),
            op.cost);
    }

    // Applies the renaming to the axiom. Returns false if the axiom can
    // never fire or does nothing.
    bool apply_to_axiom(SASAxiom& axiom) const
    {
        if (!convert_pairs(axiom.condition)) {
            return false;
        }
        const FactPair new_effect = translate_pair(axiom.effect);
        // If the effect is always false, the condition is impossible.
        assert(new_effect.value != ALWAYS_FALSE);
        if (new_effect.value == ALWAYS_TRUE) {
            return false;
        }
        axiom.effect = new_effect;
        return true;
    }

    /*
      The effect with the renaming applied, or nothing if it never changes
      the value of its variable. The precondition is renamed already.
    */
    std::optional<SASEffect> translate_cond_eff(
        const SASEffect& effect,
        const std::vector<FactPair>& precondition) const
    {
        const auto get_precondition = [&](int var) -> std::optional<int> {
            for (const auto& [pre_var, pre_val] : precondition) {
                if (pre_var == var) {
                    return pre_val;
                }
            }
            return std::nullopt;
        };

        const auto [new_var, new_post] = translate_pair(effect.fact);
        if (new_post == ALWAYS_TRUE || get_precondition(new_var) == new_post) {
            return std::nullopt;
        }

        std::vector<FactPair> new_cond = effect.condition;
        if (!convert_pairs(new_cond)) {
            // The effect condition can never be satisfied.
            return std::nullopt;
        }

        for (const auto& [cond_var, cond_value] : new_cond) {
            const std::optional<int> pre_value = get_precondition(cond_var);
            if (pre_value && *pre_value != cond_value) {
                // The effect condition contradicts the precondition.
                return std::nullopt;
            }
        }

        // The effect can trigger as far as the analysis can tell, so its
        // value is reachable.
        assert(new_post != ALWAYS_FALSE);
        return SASEffect{.fact = {.var = new_var, .value = new_post},
                         .condition = std::move(new_cond)};
    }
};

} // namespace

SimplificationResult
filter_unreachable_propositions(SASTask& sas_task, bool filter_unimportant_ops)
{
    const DomainTransitionGraphs dtgs(sas_task);
    VarValueRenaming renaming;
    for (std::size_t var = 0; var != sas_task.variables.ranges.size(); ++var) {
        renaming.register_variable(
            sas_task.init.values[var],
            dtgs.reachable(static_cast<int>(var), sas_task.init.values[var]));
    }
    const SimplificationResult result =
        renaming.apply_to_task(sas_task, filter_unimportant_ops);
    if (result == SimplificationResult::SIMPLIFIED) {
        std::println("{} propositions removed", renaming.num_removed_values);
    }
    return result;
}

} // namespace translate
