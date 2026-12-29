#ifndef PROBFD_MERGE_AND_SHRINK_TYPES_H
#define PROBFD_MERGE_AND_SHRINK_TYPES_H

#include "probfd/value_type.h"

#include <forward_list>
#include <vector>

namespace probfd::merge_and_shrink {

static constexpr int PRUNED_STATE = -1;

/*
  An equivalence class is a set of abstract states that shall be
  mapped (shrunk) to the same abstract state.

  An equivalence relation is a partitioning of states into
  equivalence classes. It may omit certain states entirely; these
  will be dropped completely and receive and h value of infinity.
*/
using StateEquivalenceClass = std::forward_list<int>;
using StateEquivalenceRelation = std::vector<StateEquivalenceClass>;

/*
  The termination costs of the non-goal states and of the goal states of the
  factored transition system.
*/
struct TerminationCostPair {
    value_t non_goal_termination_cost;
    value_t goal_termination_cost;
};

} // namespace probfd::merge_and_shrink

#endif
