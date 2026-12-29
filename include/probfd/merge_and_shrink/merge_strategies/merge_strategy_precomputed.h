#ifndef PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_STRATEGY_PRECOMPUTED_H
#define PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_STRATEGY_PRECOMPUTED_H

#include "probfd/merge_and_shrink/merge_strategies/merge_strategy.h"

#include <memory>

namespace downward::merge_and_shrink {
class MergeTree;
}

namespace probfd::merge_and_shrink::merge_strategies {
class MergeStrategyPrecomputed : public MergeStrategy {
    std::unique_ptr<downward::merge_and_shrink::MergeTree> merge_tree;

public:
    explicit MergeStrategyPrecomputed(
        std::unique_ptr<downward::merge_and_shrink::MergeTree> merge_tree);

    ~MergeStrategyPrecomputed() override;

    std::pair<int, int> get_next(const FactoredTransitionSystem& fts) override;
};

} // namespace probfd::merge_and_shrink::merge_strategies

#endif
