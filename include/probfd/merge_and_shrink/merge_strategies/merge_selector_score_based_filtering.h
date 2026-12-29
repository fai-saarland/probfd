#ifndef PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SELECTOR_SCORE_BASED_FILTERING_H
#define PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SELECTOR_SCORE_BASED_FILTERING_H

#include "probfd/merge_and_shrink/merge_strategies/merge_selector.h"

#include <memory>
#include <vector>

namespace probfd::merge_and_shrink::merge_strategies {
class MergeScoringFunction;
}

namespace probfd::merge_and_shrink::merge_strategies {

class MergeSelectorScoreBasedFiltering : public MergeSelector {
    std::vector<std::shared_ptr<MergeScoringFunction>> merge_scoring_functions;

public:
    explicit MergeSelectorScoreBasedFiltering(
        std::vector<std::shared_ptr<MergeScoringFunction>> scoring_functions);

    std::pair<int, int> select_merge(
        const FactoredTransitionSystem& fts,
        const std::vector<int>& indices_subset) const override;

    bool requires_liveness() const override;
    bool requires_goal_distances() const override;
};

} // namespace probfd::merge_and_shrink::merge_strategies

#endif
