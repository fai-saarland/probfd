#include "probfd/merge_and_shrink/prune_strategies/prune_strategy.h"

#include "probfd/merge_and_shrink/transition_system.h"

namespace probfd::merge_and_shrink::prune_strategies {

StateEquivalenceRelation PruneStrategy::compute_pruning_abstraction(
    const TransitionSystem& ts,
    const Distances& distances,
    downward::utils::LogProxy& log)
{
    const int num_states = ts.get_size();

    std::vector<bool> is_pruned(num_states, false);
    prune_states(ts, distances, is_pruned, log);

    StateEquivalenceRelation state_equivalence_relation;
    state_equivalence_relation.reserve(num_states);

    for (int state = 0; state < num_states; ++state) {
        if (!is_pruned[state]) state_equivalence_relation.push_back({state});
    }

    return state_equivalence_relation;
}

} // namespace probfd::merge_and_shrink::prune_strategies
