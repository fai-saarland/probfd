#ifndef DOWNWARD_PLUGINS_MERGE_AND_SHRINK_MERGE_TREE_OPTIONS_H
#define DOWNWARD_PLUGINS_MERGE_AND_SHRINK_MERGE_TREE_OPTIONS_H

#include <memory>
#include <tuple>

namespace downward::merge_and_shrink {
class MergeUpdateStrategy;
}

namespace language::plugins {
class Feature;
} // namespace language::plugins

namespace downward::cli::merge_and_shrink {

void add_merge_tree_options_to_feature(language::plugins::Feature& feature);

using MergeTreeArgs = std::tuple<
    std::shared_ptr<downward::merge_and_shrink::MergeUpdateStrategy>>;

} // namespace downward::cli::merge_and_shrink

#endif