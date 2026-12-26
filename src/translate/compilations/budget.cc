#include "translate/compilations/budget.h"

#include "translate/common/errors.h"
#include "translate/common/rational.h"
#include "translate/sas_tasks.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <string>
#include <utility>
#include <vector>

namespace translate::compilations {

namespace {

// The variable of the budget.
constexpr int BUDGET_VAR = 0;

// The amount by which the operator reduces the budget.
common::Rational
get_budget_cost(const SASOperator& op, BudgetCostType cost_type)
{
    switch (cost_type) {
    case BudgetCostType::COST: return op.cost;
    case BudgetCostType::ONE: return 1;
    case BudgetCostType::PLUS_ONE: return op.cost + 1;
    case BudgetCostType::MIN_ONE: return std::max(common::Rational(1), op.cost);
    }
    std::unreachable();
}

// The budget cost as an integer. Throws IncompatibleOptionsError if it is none.
std::int64_t get_integer_cost(const SASOperator& op, BudgetCostType cost_type)
{
    const common::Rational cost = get_budget_cost(op, cost_type);
    if (cost.get_denominator() != 1) {
        throw common::IncompatibleOptionsError(
            std::format(
                "The budget compilation needs integer costs! Got {}.",
                cost.to_string()));
    }
    return cost.get_numerator();
}

FactPair shift_fact_pair(const FactPair& pair)
{
    return {.var = pair.var + 1, .value = pair.value};
}

std::vector<FactPair> shift_fact_pairs(const std::vector<FactPair>& pairs)
{
    std::vector<FactPair> result;
    result.reserve(pairs.size());
    for (const FactPair& pair : pairs) {
        result.push_back(shift_fact_pair(pair));
    }
    return result;
}

std::vector<SASEffect> shift_cond_eff(const std::vector<SASEffect>& cond_eff)
{
    std::vector<SASEffect> result;
    result.reserve(cond_eff.size());
    for (const SASEffect& effect : cond_eff) {
        result.push_back(
            {.fact = shift_fact_pair(effect.fact),
             .condition = shift_fact_pairs(effect.condition)});
    }
    return result;
}

void augment_variables(SASTask& sas_task, int budget)
{
    SASVariables& variables = sas_task.variables;
    variables.ranges.insert(variables.ranges.begin(), budget + 1);
    variables.axiom_layers.insert(variables.axiom_layers.begin(), -1);
    std::vector<std::string> value_names;
    value_names.reserve(static_cast<std::size_t>(budget) + 1);
    for (int value = 0; value <= budget; ++value) {
        value_names.push_back(std::format("Atom budget({})", value));
    }
    variables.value_names.insert(
        variables.value_names.begin(),
        std::move(value_names));

    sas_task.init.values.insert(sas_task.init.values.begin(), budget);
    sas_task.goal.pairs = shift_fact_pairs(sas_task.goal.pairs);

    for (SASMutexGroup& mutex : sas_task.mutexes) {
        mutex.facts = shift_fact_pairs(mutex.facts);
    }
}

SASOperator shift_operator(const SASOperator& op)
{
    std::vector<SASOutcome> outcomes;
    outcomes.reserve(op.outcomes.size());
    for (const SASOutcome& outcome : op.outcomes) {
        outcomes.emplace_back(
            outcome.probability,
            shift_cond_eff(outcome.cond_eff));
    }
    return SASOperator(
        op.name,
        shift_fact_pairs(op.precondition),
        std::move(outcomes),
        op.cost);
}

// The copy of the operator for the budget, which reduces it by the cost.
SASOperator
augment_operator(const SASOperator& op, std::int64_t budget, std::int64_t cost)
{
    const std::int64_t remaining = budget - cost;
    std::string name = std::format(
        "({} budget{} budget{})",
        op.name.substr(1, op.name.size() - 2),
        budget,
        remaining);

    std::vector<FactPair> precondition = shift_fact_pairs(op.precondition);
    precondition.emplace_back(BUDGET_VAR, static_cast<int>(budget));

    std::vector<SASOutcome> outcomes;
    outcomes.reserve(op.outcomes.size());
    for (const SASOutcome& outcome : op.outcomes) {
        std::vector<SASEffect> cond_eff = shift_cond_eff(outcome.cond_eff);
        cond_eff.push_back(
            {.fact = {.var = BUDGET_VAR, .value = static_cast<int>(remaining)},
             .condition = {}});
        outcomes.emplace_back(outcome.probability, std::move(cond_eff));
    }
    return SASOperator(
        std::move(name),
        std::move(precondition),
        std::move(outcomes),
        op.cost);
}

} // namespace

void augment_task_by_budget(
    SASTask& sas_task,
    int budget,
    BudgetCostType cost_type)
{
    augment_variables(sas_task, budget);

    std::vector<SASOperator> new_operators;
    for (const SASOperator& op : sas_task.operators) {
        const std::int64_t cost = get_integer_cost(op, cost_type);
        if (cost == 0) {
            new_operators.push_back(shift_operator(op));
        } else if (cost <= budget) {
            for (std::int64_t b = cost; b <= budget; ++b) {
                new_operators.push_back(augment_operator(op, b, cost));
            }
        }
    }
    sas_task.operators = std::move(new_operators);

    for (SASAxiom& axiom : sas_task.axioms) {
        axiom.condition = shift_fact_pairs(axiom.condition);
        axiom.effect = shift_fact_pair(axiom.effect);
    }
}

} // namespace translate::compilations
