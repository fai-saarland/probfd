#ifndef TRANSLATE_FACT_GROUPS_H
#define TRANSLATE_FACT_GROUPS_H

#include "translate/pddl/conditions.h"
#include "translate/pddl/tasks.h"

#include <ostream>
#include <string>
#include <vector>

namespace translate::instantiation {
struct InstantiatedTask;
}

namespace translate {

struct Options;

// The result of compute_groups.
struct FactGroups {
    // The groups that become the variables, sorted.
    std::vector<std::vector<pddl::AtomPtr>> groups;

    /*
      All groups of the invariants, sorted, and then each atom that none of
      them has as a group of its own, sorted.
    */
    std::vector<std::vector<pddl::AtomPtr>> mutex_groups;

    // The names of the values of each variable.
    std::vector<std::vector<std::string>> translation_key;

    void dump(std::ostream& out) const;
};

/*
  Computes the groups of atoms that become the variables, the mutex groups
  and the translation key of the determinized task. The outcomes of an action
  share its reachable parameters.
*/
FactGroups compute_groups(
    const pddl::Task& task,
    const instantiation::InstantiatedTask& instantiated_task,
    const Options& options);

} // namespace translate

#endif
