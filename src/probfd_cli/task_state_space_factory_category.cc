#include "probfd_cli/task_state_space_factory_category.h"

#include "language/plugins/registry.h"

#include "probfd/task_state_space_factory.h"

using namespace language::plugins;

namespace probfd::cli {

void add_task_state_space_factory_category(Registry& registry)
{
    registry.insert_type_information<TaskStateSpaceFactory>(
        "TaskStateSpaceFactory");
}

} // namespace probfd::cli