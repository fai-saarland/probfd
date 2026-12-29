#ifndef PROBFD_CLI_MERGE_AND_SHRINK_MERGE_AND_SHRINK_ALGORITHM_OPTIONS_H
#define PROBFD_CLI_MERGE_AND_SHRINK_MERGE_AND_SHRINK_ALGORITHM_OPTIONS_H

#include "language/bindings/argument.h"

#include "probfd/merge_and_shrink/label_reductions/label_reduction_factory.h"

#include "downward/utils/timer.h"

#include <memory>

namespace probfd::merge_and_shrink {
class MergeStrategyFactory;
class ShrinkStrategy;
class LabelReduction;
class PruneStrategy;
} // namespace probfd::merge_and_shrink

namespace probfd::cli::merge_and_shrink {

using MergeAndShrinkAlgorithmArgs = std::tuple<
    std::shared_ptr<probfd::merge_and_shrink::MergeStrategyFactory>,
    std::shared_ptr<probfd::merge_and_shrink::ShrinkStrategy>,
    std::shared_ptr<probfd::merge_and_shrink::PruneStrategy>,
    std::shared_ptr<probfd::merge_and_shrink::LabelReductionFactory>,
    int,
    int,
    int,
    downward::utils::FSeconds>;

extern language::bindings::ArgumentGroup<
    std::tuple_size_v<MergeAndShrinkAlgorithmArgs>>
get_merge_and_shrink_algorithm_arguments();

using TransitionSystemSizeLimitArgs = std::tuple<int, int, int>;

extern language::bindings::ArgumentGroup<
    std::tuple_size_v<TransitionSystemSizeLimitArgs>>
get_transition_system_size_limit_arguments();

} // namespace probfd::cli::merge_and_shrink

#endif
