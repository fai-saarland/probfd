#ifndef DOWNWARD_PLUGINS_MERGE_AND_SHRINK_MERGE_TREE_OPTIONS_H
#define DOWNWARD_PLUGINS_MERGE_AND_SHRINK_MERGE_TREE_OPTIONS_H

#include "language/bindings/argument.h"

#include <memory>
#include <tuple>

namespace downward::merge_and_shrink {
class MergeUpdateStrategy;
}

namespace downward::cli::merge_and_shrink {

using MergeTreeArgs = std::tuple<
    std::shared_ptr<downward::merge_and_shrink::MergeUpdateStrategy>>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<MergeTreeArgs>>
get_merge_tree_arguments();

} // namespace downward::cli::merge_and_shrink

#endif