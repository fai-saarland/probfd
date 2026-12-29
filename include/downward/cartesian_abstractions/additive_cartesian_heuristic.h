#ifndef CEGAR_ADDITIVE_CARTESIAN_HEURISTIC_H
#define CEGAR_ADDITIVE_CARTESIAN_HEURISTIC_H

#include "downward/heuristic.h"
#include "downward/utils/durations.h"

#include <vector>

namespace downward::cartesian_abstractions {
class CartesianHeuristicFunction;
class SubtaskGenerator;
enum class PickSplit;

/*
  Store CartesianHeuristicFunctions and compute overall heuristic by
  summing all of their values.
*/
class AdditiveCartesianHeuristic : public Heuristic {
    const std::vector<CartesianHeuristicFunction> heuristic_functions;

protected:
    int compute_heuristic(const State& ancestor_state) override;

public:
    AdditiveCartesianHeuristic(
        const std::string& description,
        utils::Verbosity verbosity,
        SharedAbstractTask original_task,
        TaskTransformationResult transformation_result,
        bool cache_estimates,
        const std::vector<std::shared_ptr<SubtaskGenerator>>& subtasks,
        int max_states,
        int max_transitions,
        utils::FSeconds max_time,
        PickSplit pick,
        bool use_general_costs,
        utils::RandomNumberGenerator& rng);

    AdditiveCartesianHeuristic(
        const std::string& description,
        utils::Verbosity verbosity,
        SharedAbstractTask original_task,
        const std::shared_ptr<TaskTransformation>& transformation,
        bool cache_estimates,
        const std::vector<std::shared_ptr<SubtaskGenerator>>& subtasks,
        int max_states,
        int max_transitions,
        utils::FSeconds max_time,
        PickSplit pick,
        bool use_general_costs,
        utils::RandomNumberGenerator& rng);
};
} // namespace cartesian_abstractions

#endif
