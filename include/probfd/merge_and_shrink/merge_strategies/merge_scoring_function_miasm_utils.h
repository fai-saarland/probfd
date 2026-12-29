#ifndef PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SCORING_FUNCTION_MIASM_UTILS_H
#define PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SCORING_FUNCTION_MIASM_UTILS_H

#include <memory>

namespace downward::utils {
class LogProxy;
}

namespace probfd::merge_and_shrink {
class FactoredTransitionSystem;
class TransitionSystem;
} // namespace probfd::merge_and_shrink

namespace probfd::merge_and_shrink::shrink_strategies {
class ShrinkStrategy;
}

namespace probfd::merge_and_shrink::merge_strategies {

/*
  Copy the two transition systems at the given indices, possibly shrink them
  according to the same rules as merge-and-shrink does, and return their
  product.
*/
extern std::unique_ptr<TransitionSystem> shrink_before_merge_externally(
    const FactoredTransitionSystem& fts,
    int index1,
    int index2,
    const shrink_strategies::ShrinkStrategy& shrink_strategy,
    size_t max_states,
    size_t max_states_before_merge,
    size_t shrink_threshold_before_merge,
    downward::utils::LogProxy& log);

} // namespace probfd::merge_and_shrink::merge_strategies

#endif
