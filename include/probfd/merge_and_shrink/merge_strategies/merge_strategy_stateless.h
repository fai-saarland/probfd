#ifndef PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_STRATEGY_STATELESS_H
#define PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_STRATEGY_STATELESS_H

#include "probfd/merge_and_shrink/merge_strategies/merge_strategy.h"

#include <memory>

namespace probfd::merge_and_shrink::merge_strategies {
class MergeSelector;
}

namespace probfd::merge_and_shrink::merge_strategies {

class MergeStrategyStateless : public MergeStrategy {
    const std::shared_ptr<MergeSelector> merge_selector;

public:
    explicit MergeStrategyStateless(
        const std::shared_ptr<MergeSelector>& merge_selector);

    std::pair<int, int> get_next(const FactoredTransitionSystem& fts) override;
};

} // namespace probfd::merge_and_shrink::merge_strategies

#endif
