#include "probfd/merge_and_shrink/prune_strategies/prune_strategy_reachable.h"

#include "probfd/merge_and_shrink/distances.h"
#include "probfd/merge_and_shrink/transition_system.h"

#include "downward/utils/log_proxy.h"

using namespace downward;

namespace probfd::merge_and_shrink::prune_strategies {

void PruneStrategyReachable::prune_states(
    const TransitionSystem& ts,
    const Distances&,
    std::vector<bool>& is_pruned,
    utils::LogProxy& log)
{
    const int num_states = ts.get_size();

    std::vector<bool> is_reachable(num_states, false);
    if (ts.get_init_state() != PRUNED_STATE) {
        compute_forward_reachability(
            ts,
            [&](int state) -> bool { return is_pruned[state]; },
            is_reachable);
    }

    int unreachable = 0;
    for (int state = 0; state < num_states; ++state) {
        if (!is_pruned[state] && !is_reachable[state]) {
            is_pruned[state] = true;
            ++unreachable;
        }
    }

    if (log.is_at_least_verbose() && unreachable > 0) {
        log.print(ts.tag());
        log.println("pruned: {} unreachable states", unreachable);
    }
}

bool PruneStrategyReachable::requires_liveness() const
{
    return false;
}

bool PruneStrategyReachable::requires_goal_distances() const
{
    return false;
}

void PruneStrategyReachable::dump_options(utils::LogProxy& log) const
{
    log.print("reachable");
}

} // namespace probfd::merge_and_shrink::prune_strategies
