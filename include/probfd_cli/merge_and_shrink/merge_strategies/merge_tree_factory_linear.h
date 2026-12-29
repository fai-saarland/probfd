#ifndef PROBFD_CLI_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_TREE_FACTORY_LINEAR_H
#define PROBFD_CLI_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_TREE_FACTORY_LINEAR_H

namespace language::plugins {
class Registry;
}

namespace probfd::cli::merge_and_shrink::merge_strategies {

void add_merge_tree_factory_linear_feature(
    language::plugins::Registry& registry);

}

#endif