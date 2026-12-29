#ifndef PROBFD_MERGE_AND_SHRINK_PRUNE_STRATEGIES_PRUNE_STRATEGY_SOLVABLE_H
#define PROBFD_MERGE_AND_SHRINK_PRUNE_STRATEGIES_PRUNE_STRATEGY_SOLVABLE_H

#include "probfd/merge_and_shrink/prune_strategies/prune_strategy.h"

namespace downward::utils {
class LogProxy;
}

namespace probfd::merge_and_shrink {
class Distances;
class TransitionSystem;
} // namespace probfd::merge_and_shrink

namespace probfd::merge_and_shrink::prune_strategies {

class PruneStrategySolvable : public PruneStrategy {
public:
    StateEquivalenceRelation compute_pruning_abstraction(
        const TransitionSystem& ts,
        const Distances& distances,
        downward::utils::LogProxy& log) override;

    bool requires_liveness() const override;
    bool requires_goal_distances() const override;

    void dump_options(downward::utils::LogProxy&) const override {}
};

} // namespace probfd::merge_and_shrink::prune_strategies

#endif
