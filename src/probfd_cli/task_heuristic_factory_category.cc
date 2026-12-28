#include "probfd_cli/task_heuristic_factory_category.h"

#include "language/plugins/registry.h"

#include "probfd/task_heuristic_factory.h"

using namespace language::plugins;

namespace probfd::cli {

void add_task_heuristic_factory_category(Registry& registry)
{
    registry.insert_type_information<TaskHeuristicFactory>(
        "TaskHeuristicFactory");
}

} // namespace probfd::cli