#ifndef PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_STRATEGY_SCCS_TREE_H
#define PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_STRATEGY_SCCS_TREE_H

#include "probfd/merge_and_shrink/merge_strategies/merge_strategy.h"
#include "probfd/probabilistic_task.h"

#include <memory>
#include <vector>

namespace downward::merge_and_shrink {
class MergeTree;
}

namespace probfd::merge_and_shrink::merge_strategies {
class MergeSelector;
class MergeTreeFactory;
} // namespace probfd::merge_and_shrink::merge_strategies

namespace probfd::merge_and_shrink::merge_strategies {

class MergeStrategySCCsTree : public MergeStrategy {
    SharedProbabilisticTask task;

    std::shared_ptr<MergeTreeFactory> merge_tree_factory;
    std::vector<std::vector<int>> non_singleton_cg_sccs;

    std::unique_ptr<downward::merge_and_shrink::MergeTree> current_merge_tree;
    std::vector<int> current_ts_indices;

public:
    MergeStrategySCCsTree(
        SharedProbabilisticTask task,
        const std::shared_ptr<MergeTreeFactory>& merge_tree_factory,
        std::vector<std::vector<int>>&& non_singleton_cg_sccs);

    ~MergeStrategySCCsTree() override;

    std::pair<int, int> get_next(const FactoredTransitionSystem& fts) override;
};

} // namespace probfd::merge_and_shrink::merge_strategies

#endif
