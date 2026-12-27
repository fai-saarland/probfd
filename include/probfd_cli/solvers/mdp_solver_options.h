#ifndef PROBFD_CLI_SOLVERS_MDP_SOLVER_H
#define PROBFD_CLI_SOLVERS_MDP_SOLVER_H

#include "probfd_cli/solvers/mdp_solver_options_fwd.h"

#include "language/bindings/argument.h"

/// This namespace contains the solver plugins for various search algorithms.
namespace probfd::cli::solvers {

extern language::bindings::ArgumentGroup<
    std::tuple_size_v<MDPSolverNoAlgorithmArgs>>
get_base_solver_arguments_except_algorithm();

extern language::bindings::ArgumentGroup<std::tuple_size_v<MDPSolverArgs>>
get_base_solver_arguments();

} // namespace probfd::cli::solvers

#endif // PROBFD_CLI_SOLVERS_MDP_SOLVER_H
