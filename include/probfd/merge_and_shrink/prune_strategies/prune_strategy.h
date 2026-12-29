#ifndef PROBFD_MERGE_AND_SHRINK_PRUNE_STRATEGIES_PRUNE_STRATEGY_H
#define PROBFD_MERGE_AND_SHRINK_PRUNE_STRATEGIES_PRUNE_STRATEGY_H

#include "probfd/merge_and_shrink/types.h"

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
  A pruning strategy specifies which states from a factor are pruned in between
  merge steps.
*/
class PruneStrategy {
public:
    virtual ~PruneStrategy() = default;

    /*
      Computes the pruning abstraction of the given transition system, which
      contains a singleton equivalence class for every state that is not
      pruned.
    */
    StateEquivalenceRelation compute_pruning_abstraction(
        const TransitionSystem& ts,
        const Distances& distances,
        downward::utils::LogProxy& log);

    /*
      Marks the states of the given transition system that are pruned by this
      strategy. States that are already marked as pruned are considered to be
      removed from the transition system, together with all transitions that
      start or end in them. The given distances are the distances of the
      transition system without any pruning.
    */
    virtual void prune_states(
        const TransitionSystem& ts,
        const Distances& distances,
        std::vector<bool>& is_pruned,
        downward::utils::LogProxy& log) = 0;

    virtual bool requires_liveness() const = 0;
    virtual bool requires_goal_distances() const = 0;

    virtual void dump_options(downward::utils::LogProxy& log) const = 0;
};

} // namespace probfd::merge_and_shrink::prune_strategies

#endif
