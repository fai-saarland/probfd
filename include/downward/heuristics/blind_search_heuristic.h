#ifndef HEURISTICS_BLIND_SEARCH_HEURISTIC_H
#define HEURISTICS_BLIND_SEARCH_HEURISTIC_H

#include "downward/heuristic.h"

namespace downward::blind_search_heuristic {
class BlindSearchHeuristic : public Heuristic {
    int min_operator_cost;

protected:
    int compute_heuristic(const State& ancestor_state) override;

public:
    BlindSearchHeuristic(
        const std::string& description,
        utils::Verbosity verbosity,
        SharedAbstractTask original_task,
        TaskTransformationResult transformation_result,
        bool cache_estimates);

    BlindSearchHeuristic(
        const std::string& description,
        utils::Verbosity verbosity,
        SharedAbstractTask original_task,
        const std::shared_ptr<TaskTransformation>& transformation,
        bool cache_estimates);
};
} // namespace blind_search_heuristic

#endif
