#ifndef DOWNWARD_PLUGINS_MERGE_AND_SHRINK_MERGE_AND_SHRINK_ALGORITHM_H
#define DOWNWARD_PLUGINS_MERGE_AND_SHRINK_MERGE_AND_SHRINK_ALGORITHM_H

#include "language/bindings/argument.h"

#include "downward/utils/timer.h"

#include <memory>
#include <tuple>

namespace downward::merge_and_shrink {
class LabelReduction;
class MergeStrategyFactory;
class ShrinkStrategy;
} // namespace downward::merge_and_shrink

namespace downward::cli::merge_and_shrink {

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

extern language::bindings::ArgumentGroup<
    std::tuple_size_v<MergeAndShrinkAlgorithmArgs>>
get_merge_and_shrink_algorithm_arguments();

using TransitionSystemSizeLimitArgs = std::tuple<int, int, int>;

extern language::bindings::ArgumentGroup<
    std::tuple_size_v<TransitionSystemSizeLimitArgs>>
get_transition_system_size_limit_arguments();

} // namespace downward::cli::merge_and_shrink

#endif
