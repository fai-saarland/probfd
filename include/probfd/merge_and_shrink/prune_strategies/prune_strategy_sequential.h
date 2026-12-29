#ifndef PROBFD_MERGE_AND_SHRINK_PRUNE_STRATEGIES_PRUNE_STRATEGY_SEQUENTIAL_H
#define PROBFD_MERGE_AND_SHRINK_PRUNE_STRATEGIES_PRUNE_STRATEGY_SEQUENTIAL_H

#include "probfd/merge_and_shrink/prune_strategies/prune_strategy.h"

#include <memory>
#include <vector>

namespace downward::utils {
class LogProxy;
}

namespace probfd::merge_and_shrink {
class Distances;
class TransitionSystem;
} // namespace probfd::merge_and_shrink

namespace probfd::merge_and_shrink::prune_strategies {

/*
  Applies the given prune strategies one after the other. Each strategy sees
  the states pruned by the previous strategies as removed.
*/
class PruneStrategySequential : public PruneStrategy {
    std::vector<std::shared_ptr<PruneStrategy>> prune_strategies;

public:
    explicit PruneStrategySequential(
        std::vector<std::shared_ptr<PruneStrategy>> prune_strategies);

    void prune_states(
        const TransitionSystem& ts,
        const Distances& distances,
        std::vector<bool>& is_pruned,
        downward::utils::LogProxy& log) override;

    bool requires_liveness() const override;
    bool requires_goal_distances() const override;

    void dump_options(downward::utils::LogProxy& log) const override;
};

// Prunes nothing.
std::unique_ptr<PruneStrategy> create_prune_strategy_identity();

// Prunes the unsolvable states.
std::unique_ptr<PruneStrategy> create_prune_strategy_solvable();

// Prunes the states that are not forward-reachable from the initial state.
std::unique_ptr<PruneStrategy> create_prune_strategy_reachable();

/*
  Prunes the states that are not alive, i.e., not forward-reachable from the
  initial state via solvable states.
*/
std::unique_ptr<PruneStrategy> create_prune_strategy_alive();

} // namespace probfd::merge_and_shrink::prune_strategies

#endif
