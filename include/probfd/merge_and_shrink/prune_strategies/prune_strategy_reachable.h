#ifndef PROBFD_MERGE_AND_SHRINK_PRUNE_STRATEGIES_PRUNE_STRATEGY_REACHABLE_H
#define PROBFD_MERGE_AND_SHRINK_PRUNE_STRATEGIES_PRUNE_STRATEGY_REACHABLE_H

#include "probfd/merge_and_shrink/prune_strategies/prune_strategy.h"

namespace downward::utils {
class LogProxy;
}

namespace probfd::merge_and_shrink {
class Distances;
class TransitionSystem;
} // namespace probfd::merge_and_shrink

namespace probfd::merge_and_shrink::prune_strategies {

// Prunes the states that are not forward-reachable from the initial state.
class PruneStrategyReachable : public PruneStrategy {
public:
    void prune_states(
        const TransitionSystem& ts,
        const Distances& distances,
        std::vector<bool>& is_pruned,
        downward::utils::LogProxy& log) override;

    bool requires_liveness() const override;
    bool requires_goal_distances() const override;

    void dump_options(downward::utils::LogProxy& log) const override;
};

} // namespace probfd::merge_and_shrink::prune_strategies

#endif
