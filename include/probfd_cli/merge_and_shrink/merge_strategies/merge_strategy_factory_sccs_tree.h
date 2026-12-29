#ifndef PROBFD_CLI_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_STRATEGY_FACTORY_SCCS_TREE_H
#define PROBFD_CLI_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_STRATEGY_FACTORY_SCCS_TREE_H

namespace language::plugins {
class Registry;
}

namespace probfd::cli::merge_and_shrink::merge_strategies {

void add_merge_strategy_factory_sccs_tree_feature(
    language::plugins::Registry& registry);

}

#endif