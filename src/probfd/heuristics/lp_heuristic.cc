#include "probfd/heuristics/lp_heuristic.h"

#include "probfd/task_utils/task_properties.h"

#include "probfd/probabilistic_operator_space.h"
#include "probfd/termination_costs.h"

#include "downward/operator_cost_function.h"

#include <algorithm>

namespace probfd::heuristics::detail {

TrivialTerminationCosts
get_trivial_termination_costs(const SharedProbabilisticTask& task)
{
    const value_t min_operator_cost = task_properties::get_min_operator_cost(
        get_operators(task),
        get_cost_function(task));

    if (min_operator_cost < 0_vt) {
        return {};
    }

    const TerminationCosts& termination_costs = get_termination_costs(task);
    const value_t goal_cost = termination_costs.get_goal_termination_cost();
    const value_t non_goal_cost =
        termination_costs.get_non_goal_termination_cost();
    const value_t min_cost = std::min(goal_cost, non_goal_cost);

    TrivialTerminationCosts result;

    if (goal_cost <= min_cost) {
        result.goal = goal_cost;
    }
    if (non_goal_cost <= min_cost) {
        result.non_goal = non_goal_cost;
    }

    return result;
}

} // namespace probfd::heuristics::detail
