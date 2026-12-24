#ifndef TRANSLATE_TRANSLATE_TO_SAS_H
#define TRANSLATE_TRANSLATE_TO_SAS_H

#include "translate/sas_tasks.h"

#include "translate/pddl/tasks.h"

#include <string_view>

namespace translate {

struct FactGroups;
struct InstantiatedTask;
struct Options;

/*
  Translates the instantiated task into a SAS task with the variables of
  the fact groups, as pddl_to_sas in translate.py from the STRIPS to SAS
  dictionary to the translation of the task.
*/
SASTask translate_to_sas(
    const pddl::Task& task,
    const InstantiatedTask& instantiated_task,
    const FactGroups& fact_groups,
    const Options& options);

/*
  A task with one binary variable whose goal holds initially, with the
  metric of the task, as solvable_sas_task in translate.py.
*/
SASTask solvable_sas_task(std::string_view message, const pddl::Task& task);

/*
  A task with one binary variable whose goal is unreachable, with the
  metric of the task, as unsolvable_sas_task in translate.py.
*/
SASTask unsolvable_sas_task(std::string_view message, const pddl::Task& task);

// Prints the sizes of the task and the peak memory, as dump_statistics in
// translate.py.
void dump_statistics(const SASTask& sas_task);

} // namespace translate

#endif
