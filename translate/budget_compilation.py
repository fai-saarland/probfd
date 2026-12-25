import sys

import sas_tasks
import options

## The exit code for a task that the budget compilation cannot handle, as
## TRANSLATE_ERROR in translate.py.
TRANSLATE_ERROR = 22


def budget_cost_function(op):
    if options.budget_cost_type == "cost":
        return op.cost
    elif options.budget_cost_type == "one":
        return 1
    elif options.budget_cost_type == "plus_one":
        return op.cost + 1
    elif options.budget_cost_type == "min_one":
        return max(1, op.cost)
    assert(False)


def _shift_fact_pair(pair):
    var, val = pair
    return (var + 1, val)


def _shift_fact_pairs(pairs):
    return [_shift_fact_pair(pair) for pair in pairs]


def _shift_cond_eff(cond_eff):
    return [(_shift_fact_pair(fact), _shift_fact_pairs(cond))
            for (fact, cond) in cond_eff]


def _augment_variables(sas_task, budget):
    budget_var_id = 0

    sas_task.variables.ranges = [budget + 1] + sas_task.variables.ranges
    sas_task.variables.axiom_layers = [-1] + sas_task.variables.axiom_layers
    sas_task.variables.value_names = [["Atom budget(%d)" % i for i in range(budget + 1)]] + sas_task.variables.value_names

    sas_task.init.values = [budget] + sas_task.init.values
    sas_task.goal.pairs = _shift_fact_pairs(sas_task.goal.pairs)

    for mutex in sas_task.mutexes:
        mutex.facts = _shift_fact_pairs(mutex.facts)

    return budget_var_id


def _shift_operator(op):
    outcomes = [sas_tasks.SASOutcome(outcome.probability,
                                     _shift_cond_eff(outcome.cond_eff))
                for outcome in op.outcomes]
    return sas_tasks.SASOperator(op.name, _shift_fact_pairs(op.precondition),
                                 outcomes, op.cost)


def _augment_operator(op, b, cost, budget_var_id):
    # The copy of the operator for budget b, which reduces the budget by cost.
    name = "(%s budget%d budget%d)" % (op.name[1:-1], b, b - cost)
    precondition = [(budget_var_id, b)] + _shift_fact_pairs(op.precondition)
    budget_effect = ((budget_var_id, b - cost), [])
    outcomes = [sas_tasks.SASOutcome(
                    outcome.probability,
                    [budget_effect] + _shift_cond_eff(outcome.cond_eff))
                for outcome in op.outcomes]
    return sas_tasks.SASOperator(name, precondition, outcomes, op.cost)


def _get_integer_cost(op, cost_function):
    cost = cost_function(op)
    if cost.denominator != 1:
        sys.stderr.write(
            "The budget compilation needs integer costs! Got %s.\n" % cost)
        sys.exit(TRANSLATE_ERROR)
    return int(cost)


def augment_task_by_budget(sas_task, budget, cost_function = budget_cost_function):
    budget_var_id = _augment_variables(sas_task, budget)

    new_operators = []
    for op in sas_task.operators:
        cost = _get_integer_cost(op, cost_function)
        if cost == 0:
            new_operators.append(_shift_operator(op))
        elif cost <= budget:
            for b in range(cost, budget + 1):
                new_operators.append(
                    _augment_operator(op, b, cost, budget_var_id))
    sas_task.operators = new_operators

    for axiom in sas_task.axioms:
        axiom.condition = _shift_fact_pairs(axiom.condition)
        axiom.effect = _shift_fact_pair(axiom.effect)
