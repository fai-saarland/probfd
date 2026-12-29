#ifndef PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SCORING_FUNCTION_SINGLE_RANDOM_H
#define PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SCORING_FUNCTION_SINGLE_RANDOM_H

#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function.h"

#include <memory>

namespace downward::utils {
class RandomNumberGenerator;
}

namespace probfd::merge_and_shrink::merge_strategies {

class MergeScoringFunctionSingleRandom : public MergeScoringFunction {
    std::shared_ptr<downward::utils::RandomNumberGenerator> rng;

public:
    explicit MergeScoringFunctionSingleRandom(
        std::shared_ptr<downward::utils::RandomNumberGenerator> rng);

    std::vector<double> compute_scores(
        const FactoredTransitionSystem& fts,
        const std::vector<std::pair<int, int>>& merge_candidates) override;

    bool requires_liveness() const override
    {
        return false;
    }

    bool requires_goal_distances() const override
    {
        return false;
    }
};

} // namespace probfd::merge_and_shrink::merge_strategies

#endif
