import sas_tasks

from fractions import Fraction


def augment_task_by_discount_factor(sas_task, discount):
    """Multiplies the probability of each outcome with the discount factor and
    adds an outcome to each operator that reaches the goal with the remaining
    probability."""
    leftover = Fraction(1, 1) - discount
    goal_effects = [(fact, []) for fact in sas_task.goal.pairs]

    for op in sas_task.operators:
        outcomes = [sas_tasks.SASOutcome(outcome.probability * discount,
                                         outcome.cond_eff)
                    for outcome in op.outcomes]
        outcomes.append(sas_tasks.SASOutcome(leftover, goal_effects))
        op.outcomes = outcomes
