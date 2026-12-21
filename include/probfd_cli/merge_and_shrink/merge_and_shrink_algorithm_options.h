#ifndef PROBFD_CLI_MERGE_AND_SHRINK_MERGE_AND_SHRINK_ALGORITHM_OPTIONS_H
#define PROBFD_CLI_MERGE_AND_SHRINK_MERGE_AND_SHRINK_ALGORITHM_OPTIONS_H

#include "language/plugins/options.h"

#include "probfd/merge_and_shrink/label_reduction_factory.h"

#include "downward/utils/timer.h"

#include <memory>

namespace language::plugins {
class Feature;
class Options;
} // namespace language::plugins

namespace probfd::merge_and_shrink {
class MergeStrategyFactory;
class ShrinkStrategy;
class LabelReduction;
class PruneStrategy;
} // namespace probfd::merge_and_shrink

namespace probfd::cli::merge_and_shrink {

extern void add_merge_and_shrink_algorithm_options_to_feature(
    language::plugins::Feature& feature);

using MergeAndShrinkAlgorithmArgs = std::tuple<
    std::shared_ptr<probfd::merge_and_shrink::MergeStrategyFactory>,
    std::shared_ptr<probfd::merge_and_shrink::ShrinkStrategy>,
    std::shared_ptr<probfd::merge_and_shrink::PruneStrategy>,
    std::shared_ptr<probfd::merge_and_shrink::LabelReductionFactory>,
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

} // namespace probfd::cli::merge_and_shrink

#endif
