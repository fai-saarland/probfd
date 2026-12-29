#include "downward/heuristics/blind_search_heuristic.h"

#include "downward/task_utils/task_properties.h"
#include "downward/utils/verbosity.h"

#include "downward/task_transformation.h"

#include <cstddef>
#include <downward/operator_cost_function_fwd.h>
#include <limits>
#include <utility>

using namespace std;

namespace downward::blind_search_heuristic {
BlindSearchHeuristic::BlindSearchHeuristic(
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
    , min_operator_cost(
          task_properties::get_min_operator_cost(
              get_operators(transformed_task),
              get_cost_function(transformed_task)))
{
    if (log.is_at_least_normal()) {
        log << "Initializing blind search heuristic..." << endl;
    }
}

BlindSearchHeuristic::BlindSearchHeuristic(
    const string& description,
    utils::Verbosity verbosity,
    SharedAbstractTask original_task,
    const std::shared_ptr<TaskTransformation>& transformation,
    bool cache_estimates)
    : BlindSearchHeuristic(
          description,
          verbosity,
          original_task,
          transformation->transform(original_task),
          cache_estimates)
{
}

int BlindSearchHeuristic::compute_heuristic(const State& ancestor_state)
{
    State state = convert_ancestor_state(ancestor_state);
    if (task_properties::is_goal_state(
            get_goal(transformed_task),
            state))
        return 0;
    else
        return min_operator_cost;
}

} // namespace downward::blind_search_heuristic
