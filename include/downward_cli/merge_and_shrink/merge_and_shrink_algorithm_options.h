#ifndef DOWNWARD_PLUGINS_MERGE_AND_SHRINK_MERGE_AND_SHRINK_ALGORITHM_H
#define DOWNWARD_PLUGINS_MERGE_AND_SHRINK_MERGE_AND_SHRINK_ALGORITHM_H

#include "downward/utils/timer.h"

#include <memory>
#include <tuple>

namespace language::plugins {
class Feature;
class Options;
} // namespace language::plugins

namespace downward::merge_and_shrink {
class LabelReduction;
class MergeStrategyFactory;
class ShrinkStrategy;
} // namespace downward::merge_and_shrink

namespace downward::cli::merge_and_shrink {

extern void add_merge_and_shrink_algorithm_options_to_feature(
    language::plugins::Feature& feature);

using MergeAndShrinkAlgorithmArgs = std::tuple<
    std::shared_ptr<downward::merge_and_shrink::MergeStrategyFactory>,
    std::shared_ptr<downward::merge_and_shrink::ShrinkStrategy>,
    std::shared_ptr<downward::merge_and_shrink::LabelReduction>,
    bool,
    bool,
    int,
    int,
    int,
    downward::utils::FSeconds>;

extern MergeAndShrinkAlgorithmArgs
get_merge_and_shrink_algorithm_arguments_from_options(
    const language::plugins::Options& opts);

extern void add_transition_system_size_limit_options_to_feature(
    language::plugins::Feature& feature);

using TransitionSystemSizeLimitArgs = std::tuple<int, int, int>;

extern TransitionSystemSizeLimitArgs
get_transition_system_size_limit_arguments_from_options(
    const language::plugins::Options& opts);

} // namespace downward::cli::merge_and_shrink

#endif
