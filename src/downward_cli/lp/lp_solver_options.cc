#include "downward_cli/lp/lp_solver_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"

#include "downward/lp/lp_solver.h"

using namespace std;

using namespace downward::lp;

using namespace language;

namespace downward::cli::lp {

bindings::ArgumentGroup<std::tuple_size_v<LPSolverArgs>>
get_lp_solver_argument()
{
    return bindings::join_arguments(
        bindings::Argument(
            "lpsolver",
            "external solver that should be used to solve linear programs",
            "downward::lp::LPSolverType::cplex"));
}

void document_lp_solver_notes(bindings::Feature& feature)
{
    feature.document_note(
        "Note",
        "to use an LP solver, you must build the planner with LP support. "
        "See [build instructions "
        "https://github.com/aibasel/downward/blob/main/BUILD.md].");
}

} // namespace downward::cli::lp