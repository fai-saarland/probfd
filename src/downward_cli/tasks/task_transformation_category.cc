#include "downward_cli/tasks/task_transformation_category.h"

#include "language/plugins/plugin.h"
#include "language/plugins/raw_registry.h"

#include "downward/task_transformation.h"

using namespace language::plugins;

namespace downward::cli::tasks {

void add_task_transformation_category(RawRegistry& raw_registry)
{
    auto& category = raw_registry.insert_type_information<TaskTransformation>(
        "TaskTransformation");

    // TODO: Replace empty string by synopsis for the wiki page.
    category.document_synopsis("");
}

} // namespace downward::cli::tasks