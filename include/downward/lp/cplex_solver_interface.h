#ifndef LP_CPLEX_SOLVER_INTERFACE_H
#define LP_CPLEX_SOLVER_INTERFACE_H

#include "downward/lp/solver_interface.h"

#include <memory>

namespace downward::lp {

std::unique_ptr<SolverInterface> create_cplex_interface();

} // namespace downward::lp
#endif