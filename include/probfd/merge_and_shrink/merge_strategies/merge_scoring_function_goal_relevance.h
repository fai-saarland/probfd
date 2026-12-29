#ifndef PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SCORING_FUNCTION_GOAL_RELEVANCE_H
#define PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SCORING_FUNCTION_GOAL_RELEVANCE_H

#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function.h"

namespace probfd::merge_and_shrink::merge_strategies {

class MergeScoringFunctionGoalRelevance : public MergeScoringFunction {
public:
    std::vector<double> compute_scores(
        const FactoredTransitionSystem& fts,
        const std::vector<std::pair<int, int>>& merge_candidates) override;

    bool requires_liveness() const override { return false; }
    bool requires_goal_distances() const override { return false; }
};

} // namespace probfd::merge_and_shrink::merge_strategies

#endif // PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SCORING_FUNCTION_GOAL_RELEVANCE_H
