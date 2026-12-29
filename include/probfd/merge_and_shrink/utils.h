#ifndef PROBFD_MERGE_AND_SHRINK_UTILS_H
#define PROBFD_MERGE_AND_SHRINK_UTILS_H

#include "probfd/merge_and_shrink/types.h"

#include <cstdint>
#include <vector>

namespace downward::utils {
class LogProxy;
}

namespace probfd::merge_and_shrink {
class FactoredTransitionSystem;
class TransitionSystem;
} // namespace probfd::merge_and_shrink

namespace probfd::merge_and_shrink::shrink_strategies {
class ShrinkStrategy;
} // namespace probfd::merge_and_shrink::shrink_strategies

namespace probfd::merge_and_shrink {

/*
  Compute target sizes for shrinking two transition systems with sizes size1
  and size2 before they are merged. Use the following rules:
  1) Right before merging, the transition systems may have at most
     max_states_before_merge states.
  2) Right after merging, the product may have most max_states_after_merge
     states.
  3) Transition systems are shrunk as little as necessary to satisfy the above
     constraints. (If possible, neither is shrunk at all.)
  There is often a Pareto frontier of solutions following these rules. In this
  case, balanced solutions (where the target sizes are close to each other)
  are preferred over less balanced ones.
*/
extern std::pair<std::size_t, std::size_t> compute_shrink_sizes(
    std::size_t size1,
    std::size_t size2,
    std::size_t max_states_before_merge,
    std::size_t max_states_after_merge);

/*
  This function first determines if any of the two factors at indices index1
  and index2 must be shrunk according to the given size limits max_states and
  max_states_before_merge, using the function compute_shrink_sizes (see above).
  If not, then the function further checks if any of the two factors has a
  size larger than shrink_treshold_before_merge, in which case shrinking is
  still triggered.

  If shrinking is triggered, apply the abstraction to the two factors
  within the factored transition system. Return true iff at least one of the
  factors was shrunk.
*/
extern bool shrink_before_merge_step(
    FactoredTransitionSystem& fts,
    int index1,
    int index2,
    std::size_t max_states,
    std::size_t max_states_before_merge,
    std::size_t shrink_threshold_before_merge,
    const shrink_strategies::ShrinkStrategy& shrink_strategy,
    bool compute_goal_distances,
    bool compute_liveness,
    downward::utils::LogProxy& log);

/*
  Compute the abstraction mapping based on the given state equivalence
  relation.
*/
extern std::vector<int> compute_abstraction_mapping(
    int num_states,
    const StateEquivalenceRelation& equivalence_relation);

extern bool is_goal_relevant(const TransitionSystem& ts);

/*
  Handles the defaults and the consistency of the transition system size
  limits. A value of -1 means that the limit has not been set. If neither
  max_states nor max_states_before_merge is set, max_states is set to 50000.
  If one of them is set, the other one is set so that it imposes no further
  limit. An unset threshold_before_merge is set to max_states_before_merge.
  Limits that exceed max_states are corrected, with a warning in the log.
  Throws std::invalid_argument if a limit is smaller than 1.
*/
extern void handle_shrink_limit_options_defaults(
    int& max_states,
    int& max_states_before_merge,
    int& threshold_before_merge,
    downward::utils::LogProxy& log);

} // namespace probfd::merge_and_shrink

#endif
