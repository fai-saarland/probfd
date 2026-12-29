#ifndef PROBFD_CLI_MERGE_AND_SHRINK_SHRINK_STRATEGIES_SHRINK_STRATEGY_PROBABILISTIC_BISIMULATION_H
#define PROBFD_CLI_MERGE_AND_SHRINK_SHRINK_STRATEGIES_SHRINK_STRATEGY_PROBABILISTIC_BISIMULATION_H

namespace language::plugins {
class Registry;
}

namespace probfd::cli::merge_and_shrink::shrink_strategies {

void add_shrink_strategy_probabilistic_bisimulation_feature(
    language::plugins::Registry& registry);

}

#endif