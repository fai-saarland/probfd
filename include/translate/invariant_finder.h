#ifndef TRANSLATE_INVARIANT_FINDER_H
#define TRANSLATE_INVARIANT_FINDER_H

#include "translate/pddl/actions.h"
#include "translate/pddl/conditions.h"
#include "translate/pddl/tasks.h"

#include <span>
#include <string>
#include <vector>

namespace translate {

struct Options;

// The arguments of the parameters of an action in each reachable instance.
using ActionParameters = std::vector<std::vector<std::string>>;

/*
  Finds invariants of the determinized actions and returns the groups of
  atoms of the invariants that hold exactly one atom of the initial state,
  as get_groups in invariant_finder.py. A counted argument of an atom is
  '?X'. The reachable parameters of each action make inequalities of its
  parameters part of its precondition.
*/
std::vector<std::vector<pddl::AtomPtr>> get_groups(
    const pddl::Task& task,
    std::span<const pddl::DeterminizedAction> actions,
    std::span<const ActionParameters* const> reachable_action_params,
    const Options& options);

} // namespace translate

#endif
