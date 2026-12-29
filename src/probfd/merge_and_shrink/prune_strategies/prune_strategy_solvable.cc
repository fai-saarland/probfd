#include "probfd/merge_and_shrink/prune_strategies/prune_strategy_solvable.h"

#include "probfd/merge_and_shrink/distances.h"
#include "probfd/merge_and_shrink/transition_system.h"

#include "downward/utils/log_proxy.h"

#include <cassert>

using namespace downward;

namespace probfd::merge_and_shrink::prune_strategies {

void PruneStrategySolvable::prune_states(
    const TransitionSystem& ts,
    const Distances& distances,
    std::vector<bool>& is_pruned,
    utils::LogProxy& log)
{
    assert(distances.are_goal_distances_computed());

    const int num_states = ts.get_size();
    int unsolvable = 0;
    for (int state = 0; state < num_states; ++state) {
        if (!is_pruned[state] &&
            distances.get_goal_distance(state) == INFINITE_VALUE) {
            is_pruned[state] = true;
            ++unsolvable;
        }
    }

    if (log.is_at_least_verbose() && unsolvable > 0) {
        log.print(ts.tag());
        log.println("pruned: {} unsolvable states", unsolvable);
    }
}

bool PruneStrategySolvable::requires_liveness() const
{
    return false;
}

bool PruneStrategySolvable::requires_goal_distances() const
{
    return true;
}

void PruneStrategySolvable::dump_options(utils::LogProxy& log) const
{
    log.print("solvable");
}

} // namespace probfd::merge_and_shrink::prune_strategies
