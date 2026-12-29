#include "downward/heuristics/goal_count_heuristic.h"

#include "downward/utils/verbosity.h"

#include "downward/task_transformation.h"

#include <iostream>

using namespace std;

namespace downward::goal_count_heuristic {
GoalCountHeuristic::GoalCountHeuristic(
    const string& description,
    utils::Verbosity verbosity,
    SharedAbstractTask original_task,
    TaskTransformationResult transformation_result,
    bool cache_estimates)
    : Heuristic(
          description,
          verbosity,
          std::move(original_task),
          std::move(transformation_result),
          cache_estimates)
{
    if (log.is_at_least_normal()) {
        log << "Initializing goal count heuristic..." << endl;
    }
}

GoalCountHeuristic::GoalCountHeuristic(
    const std::string& description,
    utils::Verbosity verbosity,
    SharedAbstractTask original_task,
    const std::shared_ptr<TaskTransformation>& transformation,
    bool cache_estimates)
    : GoalCountHeuristic(
          description,
          verbosity,
          original_task,
          transformation->transform(original_task),
          cache_estimates)
{
}

int GoalCountHeuristic::compute_heuristic(const State& ancestor_state)
{
    State state = convert_ancestor_state(ancestor_state);
    int unsatisfied_goal_count = 0;

    for (const auto [var, value] :
         get_goal(transformed_task)) {
        if (state[var] != value) { ++unsatisfied_goal_count; }
    }
    return unsatisfied_goal_count;
}

} // namespace downward::goal_count_heuristic
