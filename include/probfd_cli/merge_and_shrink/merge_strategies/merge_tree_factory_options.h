
#ifndef PROBFD_CLI_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_TREE_FACTORY_OPTIONS_H
#define PROBFD_CLI_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_TREE_FACTORY_OPTIONS_H

#include "language/bindings/argument.h"

#include "downward/utils/logging.h"

#include <tuple>

namespace downward::merge_and_shrink {
class MergeUpdateStrategy;
}

namespace probfd::cli::merge_and_shrink::merge_strategies {

using MergeTreeFactoryArgs = std::tuple<
    std::shared_ptr<downward::merge_and_shrink::MergeUpdateStrategy>>;

extern language::bindings::ArgumentGroup<
    std::tuple_size_v<MergeTreeFactoryArgs>>
get_merge_tree_factory_arguments();

} // namespace probfd::cli::merge_and_shrink::merge_strategies

#endif
