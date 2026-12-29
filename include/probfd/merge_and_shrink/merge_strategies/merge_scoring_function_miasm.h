#ifndef PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SCORING_FUNCTION_MIASM_H
#define PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SCORING_FUNCTION_MIASM_H

#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function.h"

#include "downward/utils/log_proxy.h"

#include <memory>
#include <optional>

namespace probfd::merge_and_shrink::shrink_strategies {
class ShrinkStrategy;
}

namespace probfd::merge_and_shrink::merge_strategies {

class MergeScoringFunctionMIASM : public MergeScoringFunction {
    const bool use_caching;
    const std::shared_ptr<shrink_strategies::ShrinkStrategy> shrink_strategy;
    const int max_states;
    const int max_states_before_merge;
    const int shrink_threshold_before_merge;
    downward::utils::LogProxy silent_log;
    std::vector<std::vector<std::optional<double>>>
        cached_scores_by_merge_candidate_indices;

public:
    MergeScoringFunctionMIASM(
        const FactoredTransitionSystem& fts,
        bool use_caching,
        std::shared_ptr<shrink_strategies::ShrinkStrategy> shrink_strategy,
        int max_states,
        int max_states_before_merge,
        int threshold_before_merge);

    std::vector<double> compute_scores(
        const FactoredTransitionSystem& fts,
        const std::vector<std::pair<int, int>>& merge_candidates) override;

    bool requires_liveness() const override { return true; }

    bool requires_goal_distances() const override { return true; }
};

} // namespace probfd::merge_and_shrink::merge_strategies

#endif
