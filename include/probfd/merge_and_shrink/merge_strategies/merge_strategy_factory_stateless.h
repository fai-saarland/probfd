#ifndef PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_STRATEGY_FACTORY_STATELESS_H
#define PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_STRATEGY_FACTORY_STATELESS_H

#include "probfd/merge_and_shrink/merge_strategies/merge_strategy_factory.h"

namespace probfd::merge_and_shrink::merge_strategies {
class MergeSelectorFactory;
}

namespace probfd::merge_and_shrink::merge_strategies {

class MergeStrategyFactoryStateless : public MergeStrategyFactory {
    std::shared_ptr<MergeSelectorFactory> merge_selector_factory;

public:
    MergeStrategyFactoryStateless(
        downward::utils::Verbosity verbosity,
        std::shared_ptr<MergeSelectorFactory> merge_selector_factory);

    std::unique_ptr<MergeStrategy> compute_merge_strategy(
        const SharedProbabilisticTask& task,
        const FactoredTransitionSystem& fts) override;

    bool requires_liveness() const override;
    bool requires_goal_distances() const override;

protected:
    std::string name() const override;

    void dump_strategy_specific_options() const override;
};

} // namespace probfd::merge_and_shrink::merge_strategies

#endif
