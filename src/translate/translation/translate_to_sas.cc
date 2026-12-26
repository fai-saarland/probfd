#include "translate/translation/translate_to_sas.h"

#include "translate/common/errors.h"
#include "translate/common/timers.h"
#include "translate/fact_groups.h"
#include "translate/instantiation/instantiate.h"
#include "translate/options.h"
#include "translate/translation/axiom_rules.h"

#include "downward/utils/system.h"

#include <algorithm>
#include <cassert>
#include <format>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <print>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>

namespace translate::translation {

namespace {

using pddl::LiteralPtr;

struct LiteralHash {
    std::size_t operator()(const LiteralPtr& literal) const
    {
        return literal->get_hash();
    }
};

struct LiteralEqual {
    bool operator()(const LiteralPtr& left, const LiteralPtr& right) const
    {
        return *left == *right;
    }
};

// The variables and values of the atoms.
using Dictionary = std::
    unordered_map<LiteralPtr, std::vector<FactPair>, LiteralHash, LiteralEqual>;

/*
  A condition: a value of each of its variables, sorted by variable.
*/
using FlatCondition = std::vector<FactPair>;

const int* get_value(const FlatCondition& condition, int var)
{
    const auto entry =
        std::ranges::lower_bound(condition, var, {}, &FactPair::var);
    return entry != condition.end() && entry->var == var ? &entry->value
                                                         : nullptr;
}

void set_value(FlatCondition& condition, int var, int val)
{
    const auto entry =
        std::ranges::lower_bound(condition, var, {}, &FactPair::var);
    if (entry != condition.end() && entry->var == var) {
        entry->value = val;
    } else {
        condition.insert(entry, {.var = var, .value = val});
    }
}

// The number of values of each variable and the variable values of each atom.
std::pair<std::vector<int>, Dictionary> strips_to_sas_dictionary(
    const std::vector<std::vector<pddl::AtomPtr>>& groups,
    [[maybe_unused]] bool assert_partial)
{
    Dictionary dictionary;
    std::vector<int> ranges;
    ranges.reserve(groups.size());
    for (std::size_t var_no = 0; var_no != groups.size(); ++var_no) {
        const std::vector<pddl::AtomPtr>& group = groups[var_no];
        for (std::size_t val_no = 0; val_no != group.size(); ++val_no) {
            dictionary[group[val_no]].emplace_back(
                static_cast<int>(var_no),
                static_cast<int>(val_no));
        }
        ranges.push_back(static_cast<int>(group.size()) + 1);
    }
    assert(
        !assert_partial ||
        std::ranges::all_of(dictionary, [](const auto& entry) {
            return entry.second.size() == 1;
        }));
    return {std::move(ranges), std::move(dictionary)};
}

// The pairs of the atom, or none. (A template, so that callers do not
// convert an atom pointer to a temporary literal pointer.)
template <typename T>
const std::vector<FactPair>&
lookup(const Dictionary& dictionary, const std::shared_ptr<const T>& atom)
{
    static const std::vector<FactPair> NO_PAIRS;
    const auto pairs = dictionary.find(atom);
    return pairs == dictionary.end() ? NO_PAIRS : pairs->second;
}

// The values that a condition allows for a variable, sorted.
struct VarValues {
    int var;
    std::vector<int> vals;
};

/*
  The conditions on the variables that are equivalent to the literals, or
  nothing if they are inconsistent. A negative literal becomes a condition on
  the variable of its atom with fewest values that does not already have one.
  The conditions are then multiplied out, the variables with fewest values first
  and their values in increasing order.
*/
std::optional<std::vector<FlatCondition>> translate_strips_conditions_aux(
    std::span<const LiteralPtr> conditions,
    const Dictionary& dictionary,
    const std::vector<int>& ranges)
{
    // The values of each variable, in the order of their first condition.
    std::vector<VarValues> condition;
    const auto find = [&](int var) -> VarValues* {
        const auto entry = std::ranges::find(condition, var, &VarValues::var);
        return entry == condition.end() ? nullptr : &*entry;
    };

    for (const LiteralPtr& fact : conditions) {
        if (fact->is_negated()) {
            // Negative conditions come later, so that a positive condition
            // can ensure them.
            continue;
        }
        /*
          For goals, the atom can be static and thus not in the dictionary.
          It is then true, since a false one would have been detected
          earlier.
        */
        for (const auto& [var, val] : lookup(dictionary, fact)) {
            if (VarValues* entry = find(var)) {
                if (!std::ranges::binary_search(entry->vals, val)) {
                    // Conflicting conditions: the operator is invalid.
                    return std::nullopt;
                }
                entry->vals = {val};
            } else {
                condition.push_back({.var = var, .vals = {val}});
            }
        }
    }

    const auto by_number_of_values = [](const VarValues& left,
                                        const VarValues& right) {
        return left.vals.size() < right.vals.size();
    };

    for (const LiteralPtr& fact : conditions) {
        if (!fact->is_negated()) {
            continue;
        }
        /*
          The negative condition is a disjunction of the other values of a
          variable of its atom, which is multiplied out below.
        */
        bool done = false;
        std::vector<VarValues> new_condition;
        for (const auto& [var, val] : lookup(dictionary, fact->positive())) {
            const int range = ranges[static_cast<std::size_t>(var)];
            std::vector<int> poss_vals;
            poss_vals.reserve(static_cast<std::size_t>(range) - 1);
            for (int value = 0; value != range; ++value) {
                if (value != val) {
                    poss_vals.push_back(value);
                }
            }
            if (VarValues* entry = find(var)) {
                // Constrain the existing condition on the variable.
                done = true;
                std::erase(entry->vals, val);
                if (entry->vals.empty()) {
                    // Conflicting conditions: the operator is invalid.
                    return std::nullopt;
                }
            } else {
                new_condition.push_back(
                    {.var = var, .vals = std::move(poss_vals)});
            }
        }
        if (!done && !new_condition.empty()) {
            // Prefer the variable with the fewest values.
            std::ranges::stable_sort(new_condition, by_number_of_values);
            condition.push_back(std::move(new_condition.front()));
        }
    }

    // Multiply out the conditions.
    std::ranges::stable_sort(condition, by_number_of_values);
    std::vector<FlatCondition> flat_conds(1);
    for (VarValues& entry : condition) {
        if (entry.vals.size() == 1) {
            for (FlatCondition& cond : flat_conds) {
                set_value(cond, entry.var, entry.vals.front());
            }
        } else {
            std::vector<FlatCondition> new_conds;
            new_conds.reserve(flat_conds.size() * entry.vals.size());
            for (const FlatCondition& cond : flat_conds) {
                for (const int val : entry.vals) {
                    FlatCondition& new_cond = new_conds.emplace_back(cond);
                    set_value(new_cond, entry.var, val);
                }
            }
            flat_conds = std::move(new_conds);
        }
    }
    return flat_conds;
}

/*
  Conditions of effects. A condition of an add effect is shared by the
  variables of the added atom.
*/
using EffectConditions = std::vector<std::shared_ptr<FlatCondition>>;

EffectConditions share(std::vector<FlatCondition> conditions)
{
    EffectConditions result;
    for (FlatCondition& condition : conditions) {
        result.push_back(std::make_shared<FlatCondition>(std::move(condition)));
    }
    return result;
}

// The conditions of the effects of a variable, by value, in the order of
// their first effect.
using EffectsOnVariable = std::vector<std::pair<int, EffectConditions>>;

EffectConditions& get_conditions(
    std::vector<std::pair<int, EffectsOnVariable>>& effects,
    int var,
    int val)
{
    auto var_entry = std::ranges::find(
        effects,
        var,
        &std::pair<int, EffectsOnVariable>::first);
    if (var_entry == effects.end()) {
        effects.emplace_back(var, EffectsOnVariable{});
        var_entry = std::prev(effects.end());
    }
    EffectsOnVariable& values = var_entry->second;
    auto val_entry = std::ranges::find(
        values,
        val,
        &std::pair<int, EffectConditions>::first);
    if (val_entry == values.end()) {
        values.emplace_back(val, EffectConditions{});
        val_entry = std::prev(values.end());
    }
    return val_entry->second;
}

using ImpliedFacts = std::map<FactPair, std::vector<FactPair>>;

// Translates conditions, operators and axioms.
class Translator {
    const Dictionary& dictionary;
    const std::vector<int>& ranges;
    const Dictionary& mutex_dict;
    const std::vector<int>& mutex_ranges;
    const ImpliedFacts& implied_facts;
    const Options& options;

public:
    int simplified_effect_condition_counter = 0;
    int added_implied_precondition_counter = 0;

    Translator(
        const Dictionary& dictionary,
        const std::vector<int>& ranges,
        const Dictionary& mutex_dict,
        const std::vector<int>& mutex_ranges,
        const ImpliedFacts& implied_facts,
        const Options& options)
        : dictionary(dictionary)
        , ranges(ranges)
        , mutex_dict(mutex_dict)
        , mutex_ranges(mutex_ranges)
        , implied_facts(implied_facts)
        , options(options)
    {
    }

    // The conditions on the variables that are equivalent to the literals.
    std::optional<std::vector<FlatCondition>>
    translate_strips_conditions(std::span<const LiteralPtr> conditions) const
    {
        if (conditions.empty()) {
            return std::vector<FlatCondition>(1);
        }
        // Check whether the condition violates any mutexes.
        if (!translate_strips_conditions_aux(
                conditions,
                mutex_dict,
                mutex_ranges)) {
            return std::nullopt;
        }
        return translate_strips_conditions_aux(conditions, dictionary, ranges);
    }

    // Adds the SAS operators of the action, one for each condition.
    void translate_strips_operator(
        const pddl::PropositionalAction& op,
        std::vector<SASOperator>& result)
    {
        translate_strips_operator(op, op.name, result);
    }

    /*
      Like the overload above, but moves the name of the action into its
      last operator and releases the action.
    */
    void translate_strips_operator(
        pddl::PropositionalAction&& op,
        std::vector<SASOperator>& result)
    {
        pddl::PropositionalAction action = std::move(op);
        std::string name = std::move(action.name);
        translate_strips_operator(action, std::move(name), result);
    }

    // Adds the SAS axioms of the axiom, one for each condition.
    void translate_strips_axiom(
        const pddl::PropositionalAxiom& axiom,
        std::vector<SASAxiom>& result) const
    {
        const std::optional<std::vector<FlatCondition>> conditions =
            translate_strips_conditions(axiom.condition);
        if (!conditions) {
            return;
        }
        const bool negated = axiom.effect->is_negated();
        const std::vector<FactPair>& pairs =
            dictionary.at(negated ? axiom.effect->positive() : axiom.effect);
        if (pairs.size() != 1) {
            throw std::logic_error("A derived atom has several variables.");
        }
        FactPair effect = pairs.front();
        if (negated) {
            effect.value = ranges[static_cast<std::size_t>(effect.var)] - 1;
        }
        for (const FlatCondition& condition : *conditions) {
            result.emplace_back(condition, effect);
        }
    }

private:
    // Adds the SAS operators of the action, with the name, which is moved.
    void translate_strips_operator(
        const pddl::PropositionalAction& op,
        std::string name,
        std::vector<SASOperator>& result)
    {
        const std::optional<std::vector<FlatCondition>> conditions =
            translate_strips_conditions(op.precondition);
        if (!conditions) {
            return;
        }
        for (std::size_t i = 0; i != conditions->size(); ++i) {
            if (i + 1 == conditions->size()) {
                result.push_back(translate_strips_operator_aux(
                    op,
                    std::move(name),
                    (*conditions)[i]));
            } else {
                result.push_back(
                    translate_strips_operator_aux(op, name, (*conditions)[i]));
            }
        }
    }

    /*
      The negation of the disjunction of conjunctions, as conditions on the
      variables, or nothing if it is unsatisfiable.
    */
    std::optional<std::vector<FlatCondition>> negate_and_translate_condition(
        const std::vector<const std::vector<LiteralPtr>*>& condition) const
    {
        if (std::ranges::any_of(condition, [](const auto* conjunction) {
                return conjunction->empty();
            })) {
            // The condition is always satisfied.
            return std::nullopt;
        }
        std::vector<FlatCondition> negation;
        std::vector<std::size_t> choices(condition.size(), 0);
        for (;;) {
            std::vector<LiteralPtr> cond;
            cond.reserve(choices.size());
            for (std::size_t i = 0; i != choices.size(); ++i) {
                cond.push_back((*condition[i])[choices[i]]->negate_literal());
            }
            if (std::optional<std::vector<FlatCondition>> translated =
                    translate_strips_conditions(cond)) {
                std::ranges::move(*translated, std::back_inserter(negation));
            }

            // The next combination, the last conjunction varying fastest.
            std::size_t position = choices.size();
            for (;;) {
                if (position == 0) {
                    if (negation.empty()) {
                        return std::nullopt;
                    }
                    return negation;
                }
                --position;
                if (++choices[position] != condition[position]->size()) {
                    break;
                }
                choices[position] = 0;
            }
        }
    }

    // The SAS operator of the action with the name for one condition.
    SASOperator translate_strips_operator_aux(
        const pddl::PropositionalAction& op,
        std::string name,
        const FlatCondition& condition)
    {
        // The conditions of the effects of each variable of each outcome.
        std::vector<std::vector<std::pair<int, EffectsOnVariable>>>
            outcome_effects;
        for (const auto& strips_outcome : op.strips_outcomes) {
            // The conditions of the effects of each variable, by value.
            std::vector<std::pair<int, EffectsOnVariable>> effects_by_variable;
            std::map<int, std::vector<const std::vector<LiteralPtr>*>>
                add_conds_by_variable;
            for (const auto& [conditions, fact] : strips_outcome.add_effects) {
                std::optional<std::vector<FlatCondition>> eff_condition_list =
                    translate_strips_conditions(conditions);
                if (!eff_condition_list) {
                    // The condition of the effect is impossible.
                    continue;
                }
                const EffectConditions shared =
                    share(std::move(*eff_condition_list));
                for (const auto& [var, val] : dictionary.at(fact)) {
                    EffectConditions& conds =
                        get_conditions(effects_by_variable, var, val);
                    conds.insert(conds.end(), shared.begin(), shared.end());
                    add_conds_by_variable[var].push_back(&conditions);
                }
            }

            std::vector<std::pair<int, EffectsOnVariable>>
                del_effects_by_variable;
            for (const auto& [conditions, fact] : strips_outcome.del_effects) {
                std::optional<std::vector<FlatCondition>> eff_condition_list =
                    translate_strips_conditions(conditions);
                if (!eff_condition_list) {
                    continue;
                }
                // Each variable gets its own copy, which receives its guard.
                for (const auto& [var, val] : dictionary.at(fact)) {
                    EffectConditions& conds =
                        get_conditions(del_effects_by_variable, var, val);
                    for (const FlatCondition& condition : *eff_condition_list) {
                        conds.push_back(
                            std::make_shared<FlatCondition>(condition));
                    }
                }
            }

            /*
              Each delete effect sets the variable to 'none of those' if the
              deleted value holds and no add effect on the variable
              triggers.
            */
            for (const auto& [var, del_effects] : del_effects_by_variable) {
                const std::optional<std::vector<FlatCondition>>
                    no_add_effect_condition = negate_and_translate_condition(
                        add_conds_by_variable[var]);
                if (!no_add_effect_condition) {
                    // There is always an add effect.
                    continue;
                }
                const int none_of_those =
                    ranges[static_cast<std::size_t>(var)] - 1;
                for (const auto& [val, conds] : del_effects) {
                    for (const std::shared_ptr<FlatCondition>& cond_ptr :
                         conds) {
                        FlatCondition& cond = *cond_ptr;
                        if (const int* value = get_value(cond, var);
                            value && *value != val) {
                            // The condition is inconsistent with the deleted
                            // atom.
                            continue;
                        }
                        // Add the guard.
                        set_value(cond, var, val);
                        // Add the condition that no add effect triggers.
                        for (const FlatCondition& no_add_cond :
                             *no_add_effect_condition) {
                            FlatCondition new_cond = cond;
                            const bool consistent = std::ranges::all_of(
                                no_add_cond,
                                [&](const FactPair& pair) {
                                    const int* value =
                                        get_value(new_cond, pair.var);
                                    if (value && *value != pair.value) {
                                        return false;
                                    }
                                    set_value(new_cond, pair.var, pair.value);
                                    return true;
                                });
                            if (consistent) {
                                get_conditions(
                                    effects_by_variable,
                                    var,
                                    none_of_those)
                                    .push_back(
                                        std::make_shared<FlatCondition>(
                                            std::move(new_cond)));
                            }
                        }
                    }
                }
            }

            outcome_effects.push_back(std::move(effects_by_variable));
        }

        FlatCondition precondition = condition;
        if (options.add_implied_preconditions) {
            add_implied_preconditions(precondition, outcome_effects);
        }

        std::vector<SASOutcome> outcomes;
        outcomes.reserve(op.strips_outcomes.size());
        for (std::size_t i = 0; i != op.strips_outcomes.size(); ++i) {
            outcomes.push_back(build_sas_outcome(
                op.strips_outcomes[i].probability,
                precondition,
                outcome_effects[i]));
        }
        return SASOperator(
            std::move(name),
            std::move(precondition),
            std::move(outcomes),
            op.weight);
    }

    /*
      Adds the precondition that a binary variable has the other value to
      each effect on the variable whose precondition is not given but
      implied by the mutexes of the precondition.
    */
    void add_implied_preconditions(
        FlatCondition& precondition,
        const std::vector<std::vector<std::pair<int, EffectsOnVariable>>>&
            outcome_effects)
    {
        std::set<FactPair> implied_precondition;
        for (const FactPair& fact : precondition) {
            const auto implied = implied_facts.find(fact);
            if (implied != implied_facts.end()) {
                implied_precondition.insert(
                    implied->second.begin(),
                    implied->second.end());
            }
        }

        const FlatCondition original = precondition;
        for (const auto& effects_by_variable : outcome_effects) {
            for (const auto& [var, effects_on_var] : effects_by_variable) {
                if (ranges[static_cast<std::size_t>(var)] != 2 ||
                    get_value(original, var)) {
                    continue;
                }
                for (const auto& [post, eff_conditions] : effects_on_var) {
                    const FactPair implied{.var = var, .value = 1 - post};
                    if (implied_precondition.contains(implied) &&
                        !get_value(precondition, var)) {
                        set_value(precondition, var, implied.value);
                        ++added_implied_precondition_counter;
                    }
                }
            }
        }
    }

    // The SAS outcome of an outcome of the action.
    SASOutcome build_sas_outcome(
        const common::Rational& probability,
        const FlatCondition& condition,
        const std::vector<std::pair<int, EffectsOnVariable>>&
            effects_by_variable)
    {
        std::vector<SASEffect> eff;
        for (const auto& [var, effects_on_var] : effects_by_variable) {
            const int* orig_pre = get_value(condition, var);
            for (const auto& [post, eff_conditions] : effects_on_var) {
                const int pre = orig_pre ? *orig_pre : -1;
                // An effect that does not change the variable is ignored.
                if (pre == post) {
                    continue;
                }
                std::vector<std::vector<FactPair>> eff_condition_lists;
                eff_condition_lists.reserve(eff_conditions.size());
                for (const auto& eff_condition : eff_conditions) {
                    eff_condition_lists.push_back(*eff_condition);
                }
                if (ranges[static_cast<std::size_t>(var)] == 2) {
                    // Apply simplifications for binary variables.
                    if (prune_stupid_effect_conditions(
                            var,
                            post,
                            eff_condition_lists,
                            effects_on_var)) {
                        ++simplified_effect_condition_counter;
                    }
                }
                for (const std::vector<FactPair>& eff_condition :
                     eff_condition_lists) {
                    /*
                      A precondition need not be an effect condition, and an
                      effect whose condition contradicts the precondition is
                      dropped.
                    */
                    std::vector<FactPair> filtered_eff_condition;
                    bool contradicts_precondition = false;
                    for (const auto& [variable, value] : eff_condition) {
                        if (const int* pre_value =
                                get_value(condition, variable)) {
                            if (*pre_value != value) {
                                contradicts_precondition = true;
                                break;
                            }
                        } else {
                            filtered_eff_condition.emplace_back(
                                variable,
                                value);
                        }
                    }
                    if (!contradicts_precondition) {
                        eff.push_back(
                            {.fact = {.var = var, .value = post},
                             .condition = std::move(filtered_eff_condition)});
                    }
                }
            }
        }
        return SASOutcome(probability, std::move(eff));
    }

    /*
      Simplifies the conditions of an effect that sets a binary variable to
      the value: a condition on the other value of the variable can be dropped
      if no effect produces that value, and a disjunction with an empty
      condition is true. Returns whether anything changed.
    */
    static bool prune_stupid_effect_conditions(
        int var,
        int val,
        std::vector<std::vector<FactPair>>& conditions,
        const EffectsOnVariable& effects_on_var)
    {
        if (conditions.size() == 1 && conditions.front().empty()) {
            return false;
        }
        assert(val == 0 || val == 1);
        const int dual_val = 1 - val;
        const FactPair dual_fact{.var = var, .value = dual_val};
        if (std::ranges::contains(
                effects_on_var,
                dual_val,
                &std::pair<int, EffectConditions>::first)) {
            return false;
        }
        bool simplified = false;
        for (std::vector<FactPair>& condition : conditions) {
            if (std::erase(condition, dual_fact) != 0) {
                simplified = true;
            }
            if (condition.empty()) {
                conditions.assign(1, {});
                return true;
            }
        }
        return simplified;
    }
};

// A task with one binary variable whose goal holds initially if solvable.
SASTask trivial_task(bool solvable, const pddl::Task& task)
{
    /*
      There are no mutexes: the only possible one is between the two values
      of the variable, which is trivial.
    */
    return SASTask(
        SASVariables{.ranges = {2},
                     .axiom_layers = {-1},
                     .value_names = {{"Atom dummy(val1)", "Atom dummy(val2)"}}},
        {},
        SASInit{.values = {0}},
        SASGoal({{.var = 0, .value = solvable ? 0 : 1}}),
        std::nullopt,
        {},
        {},
        task.metric,
        task.metric_fluent == "reward");
}

// The variable values of the atoms of each mutex group.
std::vector<std::vector<FactPair>> build_mutex_key(
    const Dictionary& strips_to_sas,
    const std::vector<std::vector<pddl::AtomPtr>>& groups)
{
    std::vector<std::vector<FactPair>> group_keys;
    group_keys.reserve(groups.size());
    for (const std::vector<pddl::AtomPtr>& group : groups) {
        std::vector<FactPair>& group_key = group_keys.emplace_back();
        for (const pddl::AtomPtr& fact : group) {
            const std::vector<FactPair>& represented_by =
                lookup(strips_to_sas, fact);
            if (!represented_by.empty()) {
                assert(represented_by.size() == 1);
                group_key.push_back(represented_by.front());
            } else {
                std::println(
                    "not in strips_to_sas, left out: {}",
                    fact->to_string());
            }
        }
    }
    return group_keys;
}

/*
  The pairs that each pair implies: an atom implies that each atom that is a
  mutex of it and has a variable of its own is false.
*/
ImpliedFacts build_implied_facts(
    const Dictionary& strips_to_sas,
    const std::vector<std::vector<pddl::AtomPtr>>& groups,
    const std::vector<std::vector<pddl::AtomPtr>>& mutex_groups)
{
    std::unordered_map<LiteralPtr, int, LiteralHash, LiteralEqual>
        lonely_propositions;
    for (std::size_t var_no = 0; var_no != groups.size(); ++var_no) {
        if (groups[var_no].size() == 1) {
            const pddl::AtomPtr& lonely_prop = groups[var_no].front();
            assert(
                (strips_to_sas.at(lonely_prop) ==
                 std::vector<FactPair>{
                     {.var = static_cast<int>(var_no), .value = 0}}));
            lonely_propositions[lonely_prop] = static_cast<int>(var_no);
        }
    }

    ImpliedFacts implied_facts;
    for (const std::vector<pddl::AtomPtr>& mutex_group : mutex_groups) {
        for (const pddl::AtomPtr& prop : mutex_group) {
            const auto prop_var = lonely_propositions.find(prop);
            if (prop_var == lonely_propositions.end()) {
                continue;
            }
            const FactPair prop_is_false{.var = prop_var->second, .value = 1};
            for (const pddl::AtomPtr& other_prop : mutex_group) {
                if (other_prop == prop) {
                    continue;
                }
                for (const FactPair& other_fact :
                     strips_to_sas.at(other_prop)) {
                    implied_facts[other_fact].push_back(prop_is_false);
                }
            }
        }
    }
    return implied_facts;
}

// Writes the file output.dump.
void dump_task(
    const std::vector<pddl::AtomPtr>& init,
    const std::vector<LiteralPtr>& goals,
    const std::vector<pddl::PropositionalAction>& actions,
    const std::vector<pddl::PropositionalAxiom>& axioms,
    const std::vector<std::pair<pddl::AtomPtr, int>>& axiom_layers)
{
    std::ofstream out("output.dump");
    std::println(out, "Initial state");
    for (const pddl::AtomPtr& atom : init) {
        std::println(out, "{}", atom->to_string());
    }
    std::println(out, "");
    std::println(out, "Goals");
    for (const LiteralPtr& goal : goals) {
        std::println(out, "{}", goal->to_string());
    }
    for (const pddl::PropositionalAction& action : actions) {
        std::println(out, "");
        std::println(out, "Action");
        action.dump(out);
    }
    for (const pddl::PropositionalAxiom& axiom : axioms) {
        std::println(out, "");
        std::println(out, "Axiom");
        axiom.dump(out);
    }
    std::println(out, "");
    std::println(out, "Axiom layers");
    for (const auto& [atom, layer] : axiom_layers) {
        std::println(out, "{}: layer {}", atom->to_string(), layer);
    }
}

// The goal as literals.
std::vector<LiteralPtr> get_goal_list(const pddl::Task& task)
{
    std::vector<pddl::ConditionPtr> parts;
    if (dynamic_cast<const pddl::Conjunction*>(task.goal.get())) {
        parts = task.goal->get_parts();
    } else {
        parts.push_back(task.goal);
    }
    std::vector<LiteralPtr> result;
    result.reserve(parts.size());
    for (const pddl::ConditionPtr& part : parts) {
        auto literal = std::dynamic_pointer_cast<const pddl::Literal>(part);
        if (!literal) {
            throw std::logic_error("The normalized goal must be literals.");
        }
        result.push_back(std::move(literal));
    }
    return result;
}

/*
  Translates the task, as translate_to_sas. If the instantiated task and the
  fact groups are not const, it moves from them and releases each action once
  it is translated. Otherwise, std::move copies.
*/
template <typename Instantiated, typename Groups>
SASTask translate_to_sas_impl(
    const pddl::Task& task,
    Instantiated& instantiated_task,
    Groups& fact_groups,
    const Options& options)
{
    const std::vector<LiteralPtr> goal_list = get_goal_list(task);

    std::vector<int> ranges;
    Dictionary strips_to_sas;
    {
        const common::Timing timing("Building STRIPS to SAS dictionary");
        std::tie(ranges, strips_to_sas) = strips_to_sas_dictionary(
            fact_groups.groups,
            options.use_partial_encoding);
    }

    std::vector<int> mutex_ranges;
    Dictionary mutex_dict;
    {
        const common::Timing timing(
            "Building dictionary for full mutex groups");
        std::tie(mutex_ranges, mutex_dict) =
            strips_to_sas_dictionary(fact_groups.mutex_groups, false);
    }

    ImpliedFacts implied_facts;
    if (options.add_implied_preconditions) {
        const common::Timing timing("Building implied facts dictionary...");
        implied_facts = build_implied_facts(
            strips_to_sas,
            fact_groups.groups,
            fact_groups.mutex_groups);
    }

    std::vector<std::vector<FactPair>> mutex_key;
    {
        const common::Timing timing("Building mutex information", true);
        if (options.use_partial_encoding) {
            mutex_key =
                build_mutex_key(strips_to_sas, fact_groups.mutex_groups);
        } else {
            /*
              Complete mutex information for the full encoding can blow up
              the size of the task quadratically.
            */
            std::println(
                "using full encoding: between-variable mutex information "
                "skipped.");
        }
    }

    Translator translator(
        strips_to_sas,
        ranges,
        mutex_dict,
        mutex_ranges,
        implied_facts,
        options);

    // Translates the task with the dictionary.
    const auto translate_task = [&]() -> SASTask {
        HandledAxioms handled_axioms;
        {
            const common::Timing timing("Processing axioms", true);
            handled_axioms = handle_axioms(
                instantiated_task.actions,
                instantiated_task.axioms,
                goal_list);
        }

        std::vector<pddl::AtomPtr> init;
        for (const pddl::InitElement& element : task.init) {
            if (const auto* atom = std::get_if<pddl::AtomPtr>(&element)) {
                init.push_back(*atom);
            }
        }
        init.insert(
            init.end(),
            handled_axioms.axiom_init.begin(),
            handled_axioms.axiom_init.end());

        if (options.dump_task) {
            // The initial atoms without the constant ones.
            std::vector<pddl::AtomPtr> nonconstant_init;
            for (const pddl::AtomPtr& atom : init) {
                if (strips_to_sas.contains(atom)) {
                    nonconstant_init.push_back(atom);
                }
            }
            dump_task(
                nonconstant_init,
                goal_list,
                instantiated_task.actions,
                handled_axioms.axioms,
                handled_axioms.axiom_layers);
        }

        /*
          By the closed world assumption, each variable has the value 'none
          of those' unless an initial atom has another one.
        */
        std::vector<int> init_values;
        init_values.reserve(ranges.size());
        for (const int range : ranges) {
            init_values.push_back(range - 1);
        }
        for (const pddl::AtomPtr& fact : init) {
            for (const auto& [var, val] : lookup(strips_to_sas, fact)) {
                const auto variable = static_cast<std::size_t>(var);
                const int curr_val = init_values[variable];
                if (curr_val != ranges[variable] - 1 && curr_val != val) {
                    throw std::logic_error(
                        std::format(
                            "Inconsistent init facts! [fact = {}]",
                            fact->to_string()));
                }
                init_values[variable] = val;
            }
        }

        const std::optional<std::vector<FlatCondition>> goal_dict_list =
            translator.translate_strips_conditions(goal_list);
        if (!goal_dict_list) {
            // The goal violates a mutex, so it is unreachable.
            return unsolvable_sas_task("Goal violates a mutex", task);
        }
        if (goal_dict_list->size() != 1) {
            throw common::UnsupportedError("Negative goal not supported");
        }
        const FlatCondition& goal_pairs = goal_dict_list->front();
        if (goal_pairs.empty()) {
            return solvable_sas_task("Empty goal", task);
        }

        std::vector<SASOperator> operators;
        for (auto& action : instantiated_task.actions) {
            translator.translate_strips_operator(std::move(action), operators);
        }
        std::vector<SASAxiom> axioms;
        for (const pddl::PropositionalAxiom& axiom : handled_axioms.axioms) {
            translator.translate_strips_axiom(axiom, axioms);
        }

        std::vector<int> axiom_layers(ranges.size(), -1);
        for (const auto& [atom, layer] : handled_axioms.axiom_layers) {
            assert(layer >= 0);
            const std::vector<FactPair>& pairs = strips_to_sas.at(atom);
            assert(pairs.size() == 1);
            axiom_layers[static_cast<std::size_t>(pairs.front().var)] = layer;
        }

        std::vector<SASMutexGroup> mutexes;
        mutexes.reserve(mutex_key.size());
        for (std::vector<FactPair>& group : mutex_key) {
            mutexes.emplace_back(std::move(group));
        }
        return SASTask(
            SASVariables{ranges,
                         std::move(axiom_layers),
                         std::move(fact_groups.translation_key)},
            std::move(mutexes),
            SASInit{.values = std::move(init_values)},
            SASGoal(goal_pairs),
            task.goal_reward,
            std::move(operators),
            std::move(axioms),
            task.metric,
            task.metric_fluent == "reward");
    };

    std::optional<SASTask> sas_task;
    {
        const common::Timing timing("Translating task", true);
        sas_task = translate_task();
    }
    std::println(
        "{} effect conditions simplified",
        translator.simplified_effect_condition_counter);
    std::println(
        "{} implied preconditions added",
        translator.added_implied_precondition_counter);
    return std::move(*sas_task);
}

} // namespace

SASTask translate_to_sas(
    const pddl::Task& task,
    const instantiation::InstantiatedTask& instantiated_task,
    const FactGroups& fact_groups,
    const Options& options)
{
    return translate_to_sas_impl(task, instantiated_task, fact_groups, options);
}

SASTask translate_to_sas(
    const pddl::Task& task,
    instantiation::InstantiatedTask&& instantiated_task,
    FactGroups&& fact_groups,
    const Options& options)
{
    return translate_to_sas_impl(task, instantiated_task, fact_groups, options);
}

SASTask solvable_sas_task(std::string_view message, const pddl::Task& task)
{
    std::println("{}! Generating solvable task...", message);
    return trivial_task(true, task);
}

SASTask unsolvable_sas_task(std::string_view message, const pddl::Task& task)
{
    std::println("{}! Generating unsolvable task...", message);
    return trivial_task(false, task);
}

void dump_statistics(const SASTask& sas_task)
{
    const std::vector<int>& ranges = sas_task.variables.ranges;
    std::println("Translator variables: {}", ranges.size());
    std::println(
        "Translator derived variables: {}",
        std::ranges::count_if(sas_task.variables.axiom_layers, [](int layer) {
            return layer >= 0;
        }));
    long long num_facts = 0;
    for (const int range : ranges) {
        num_facts += range;
    }
    std::println("Translator facts: {}", num_facts);
    std::println("Translator goal facts: {}", sas_task.goal.pairs.size());
    std::println("Translator mutex groups: {}", sas_task.mutexes.size());
    long long mutex_size = 0;
    for (const SASMutexGroup& mutex : sas_task.mutexes) {
        mutex_size += mutex.get_encoding_size();
    }
    std::println("Translator total mutex groups size: {}", mutex_size);
    std::println("Translator operators: {}", sas_task.operators.size());
    std::println("Translator axioms: {}", sas_task.axioms.size());
    std::println("Translator task size: {}", sas_task.get_encoding_size());
    std::println(
        "Translator peak memory: {} KB",
        downward::utils::get_peak_memory_in_kib().count());
}

} // namespace translate::translation
