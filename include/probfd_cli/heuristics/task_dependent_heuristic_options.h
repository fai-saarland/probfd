#ifndef PROBFD_CLI_HEURISTICS_TASK_DEPENDENT_HEURISTIC_OPTIONS_H
#define PROBFD_CLI_HEURISTICS_TASK_DEPENDENT_HEURISTIC_OPTIONS_H

#include "language/bindings/argument.h"

#include "probfd_cli/heuristics/task_dependent_heuristic_options_fwd.h"

namespace probfd::cli::heuristics {

extern language::bindings::ArgumentGroup<
    std::tuple_size_v<TaskDependentHeuristicArgs>>
get_task_dependent_heuristic_arguments();

} // namespace probfd::cli::heuristics

#endif // PROBFD_CLI_HEURISTICS_TASK_DEPENDENT_HEURISTIC_OPTIONS_H
