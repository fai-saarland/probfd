#include "probfd_cli/solvers/task_solver_factory_category.h"

#include "language/plugins/plugin.h"
#include "language/plugins/raw_registry.h"

#include "probfd/solver_interface.h"

using namespace language::plugins;

namespace probfd::cli::solvers {

void add_task_solver_factory_category(RawRegistry& raw_registry)
{
    auto& category = raw_registry.insert_type_information<TaskSolverFactory>(
        "TaskSolverFactory");
    category.document_synopsis(
        "Represents a factory that produces a generic planning problem "
        "solver for a given probabilistic planning task. Expressions passed "
        "to the search command must produce values of this type.");
}

} // namespace probfd::cli::solvers