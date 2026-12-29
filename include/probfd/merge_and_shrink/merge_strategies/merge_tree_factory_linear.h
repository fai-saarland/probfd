#ifndef PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_TREE_FACTORY_LINEAR_H
#define PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_TREE_FACTORY_LINEAR_H

#include "probfd/merge_and_shrink/merge_strategies/merge_tree_factory.h"

namespace probfd::merge_and_shrink::merge_strategies {
class FactorOrderFactory;
}

namespace probfd::merge_and_shrink::merge_strategies {

class MergeTreeFactoryLinear : public MergeTreeFactory {
    std::shared_ptr<FactorOrderFactory> factor_order_factory;

public:
    MergeTreeFactoryLinear(
        std::shared_ptr<downward::merge_and_shrink::MergeUpdateStrategy>
            merge_update_strategy,
        std::shared_ptr<FactorOrderFactory> factor_order_factory);

    std::unique_ptr<downward::merge_and_shrink::MergeTree> compute_merge_tree(
        const FactoredTransitionSystem& fts,
        const std::vector<int>& indices_subset) override;

    bool requires_liveness() const override
    {
        return false;
    }

    bool requires_goal_distances() const override
    {
        return false;
    }

protected:
    std::string name() const override;

    void
    dump_tree_specific_options(downward::utils::LogProxy& log) const override;
};

} // namespace probfd::merge_and_shrink::merge_strategies

#endif
