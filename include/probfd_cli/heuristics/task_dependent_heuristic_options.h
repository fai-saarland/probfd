#ifndef PROBFD_CLI_HEURISTICS_TASK_DEPENDENT_HEURISTIC_OPTIONS_H
#define PROBFD_CLI_HEURISTICS_TASK_DEPENDENT_HEURISTIC_OPTIONS_H

#include "probfd_cli/heuristics/task_dependent_heuristic_options_fwd.h"

namespace language::plugins {
class Feature;
} // namespace language::plugins

namespace probfd::cli::heuristics {

extern void add_task_dependent_heuristic_options_to_feature(
    language::plugins::Feature& feature);

} // namespace probfd::cli::heuristics

#endif // PROBFD_CLI_HEURISTICS_TASK_DEPENDENT_HEURISTIC_OPTIONS_H
