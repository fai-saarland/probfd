#include "probfd_cli/heuristics/task_dependent_heuristic_options.h"

#include "downward_cli/utils/logging_options.h"

using namespace language;
using namespace language::bindings;

using downward::cli::utils::get_log_arguments;

namespace probfd::cli::heuristics {

ArgumentGroup<std::tuple_size_v<TaskDependentHeuristicArgs>>
get_task_dependent_heuristic_arguments()
{
    return join_arguments();
}

} // namespace probfd::cli::heuristics
