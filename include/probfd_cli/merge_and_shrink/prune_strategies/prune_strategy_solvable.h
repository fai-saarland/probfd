#ifndef PROBFD_CLI_MERGE_AND_SHRINK_PRUNE_STRATEGIES_PRUNE_STRATEGY_SOLVABLE_H
#define PROBFD_CLI_MERGE_AND_SHRINK_PRUNE_STRATEGIES_PRUNE_STRATEGY_SOLVABLE_H

namespace language::plugins {
class Registry;
}

namespace probfd::cli::merge_and_shrink::prune_strategies {

void add_prune_strategy_solvable_feature(language::plugins::Registry& registry);

}

#endif