#ifndef TRANSLATE_TRANSLATION_TRANSLATE_TO_SAS_H
#define TRANSLATE_TRANSLATION_TRANSLATE_TO_SAS_H

#include "translate/sas_tasks.h"

#include "translate/pddl/tasks.h"

#include <string_view>

namespace translate::instantiation {
struct InstantiatedTask;
}

namespace translate {
struct FactGroups;
struct Options;
} // namespace translate

namespace translate::translation {

/*
  Translates the instantiated task into a SAS task with the variables of
  the fact groups.
*/
SASTask translate_to_sas(
    const pddl::Task& task,
    const instantiation::InstantiatedTask& instantiated_task,
    const FactGroups& fact_groups,
    const Options& options);

/*
  Like the overload above, but moves from the instantiated task and the fact
  groups and releases each action once it is translated, which lowers the
  peak memory.
*/
SASTask translate_to_sas(
    const pddl::Task& task,
    instantiation::InstantiatedTask&& instantiated_task,
    FactGroups&& fact_groups,
    const Options& options);

/*
  A task with one binary variable whose goal holds initially, with the
  metric of the task.
*/
SASTask solvable_sas_task(std::string_view message, const pddl::Task& task);

/*
  A task with one binary variable whose goal is unreachable, with the
  metric of the task.
*/
SASTask unsolvable_sas_task(std::string_view message, const pddl::Task& task);

// Prints the sizes of the task and the peak memory.
void dump_statistics(const SASTask& sas_task);

} // namespace translate::translation

#endif
