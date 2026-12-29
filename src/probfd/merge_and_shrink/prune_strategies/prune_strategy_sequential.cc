#include "probfd/merge_and_shrink/prune_strategies/prune_strategy_sequential.h"

#include "probfd/merge_and_shrink/prune_strategies/prune_strategy_reachable.h"
#include "probfd/merge_and_shrink/prune_strategies/prune_strategy_solvable.h"

#include "downward/utils/log_proxy.h"

#include <algorithm>
#include <ranges>

using namespace downward;

namespace probfd::merge_and_shrink::prune_strategies {

PruneStrategySequential::PruneStrategySequential(
    std::vector<std::shared_ptr<PruneStrategy>> prune_strategies)
    : prune_strategies(std::move(prune_strategies))
{
}

void PruneStrategySequential::prune_states(
    const TransitionSystem& ts,
    const Distances& distances,
    std::vector<bool>& is_pruned,
    utils::LogProxy& log)
{
    for (const auto& prune_strategy : prune_strategies) {
        prune_strategy->prune_states(ts, distances, is_pruned, log);
    }
}

bool PruneStrategySequential::requires_liveness() const
{
    return std::ranges::any_of(
        prune_strategies,
        &PruneStrategy::requires_liveness);
}

bool PruneStrategySequential::requires_goal_distances() const
{
    return std::ranges::any_of(
        prune_strategies,
        &PruneStrategy::requires_goal_distances);
}

void PruneStrategySequential::dump_options(utils::LogProxy& log) const
{
    log.print("sequential([");

    if (!prune_strategies.empty()) {
        prune_strategies.front()->dump_options(log);
        for (const auto& prune_strategy :
             prune_strategies | std::views::drop(1)) {
            log.print(", ");
            prune_strategy->dump_options(log);
        }
    }

    log.print("])");
}

std::unique_ptr<PruneStrategy> create_prune_strategy_identity()
{
    return std::make_unique<PruneStrategySequential>(
        std::vector<std::shared_ptr<PruneStrategy>>{});
}

std::unique_ptr<PruneStrategy> create_prune_strategy_solvable()
{
    std::vector<std::shared_ptr<PruneStrategy>> prune_strategies;
    prune_strategies.emplace_back(std::make_shared<PruneStrategySolvable>());
    return std::make_unique<PruneStrategySequential>(
        std::move(prune_strategies));
}

std::unique_ptr<PruneStrategy> create_prune_strategy_reachable()
{
    std::vector<std::shared_ptr<PruneStrategy>> prune_strategies;
    prune_strategies.emplace_back(std::make_shared<PruneStrategyReachable>());
    return std::make_unique<PruneStrategySequential>(
        std::move(prune_strategies));
}

std::unique_ptr<PruneStrategy> create_prune_strategy_alive()
{
    std::vector<std::shared_ptr<PruneStrategy>> prune_strategies;
    prune_strategies.emplace_back(std::make_shared<PruneStrategySolvable>());
    prune_strategies.emplace_back(std::make_shared<PruneStrategyReachable>());
    return std::make_unique<PruneStrategySequential>(
        std::move(prune_strategies));
}

} // namespace probfd::merge_and_shrink::prune_strategies
