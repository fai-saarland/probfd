#ifndef PROBFD_CLI_MERGE_AND_SHRINK_PRUNE_STRATEGIES_PRUNE_STRATEGY_SEQUENTIAL_H
#define PROBFD_CLI_MERGE_AND_SHRINK_PRUNE_STRATEGIES_PRUNE_STRATEGY_SEQUENTIAL_H

namespace language::plugins {
class Registry;
}

namespace probfd::cli::merge_and_shrink::prune_strategies {

void add_prune_strategy_sequential_feature(
    language::plugins::Registry& registry);

}

#endif