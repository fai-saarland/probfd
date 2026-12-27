#include "language/bindings/argument.h"

#include "downward_cli/utils/logging_options.h"

#include "probfd_cli/solvers/mdp_solver_options.h"

#include <optional>

using namespace probfd;
using namespace probfd::solvers;

using namespace language;
using namespace language::bindings;

using downward::cli::utils::get_log_arguments;

namespace probfd::cli::solvers {

ArgumentGroup<std::tuple_size_v<MDPSolverArgs>> get_base_solver_arguments()
{
    return join_arguments(
        Argument("algorithm", "The algorithm to be used by the search."),
        get_base_solver_arguments_except_algorithm());
}

ArgumentGroup<std::tuple_size_v<MDPSolverNoAlgorithmArgs>>
get_base_solver_arguments_except_algorithm()
{
    return join_arguments(
        Argument(
            "state_space",
            "The factory implementation for the task state space.",
            "default_state_space()"),
        Argument(
            "heuristic",
            "The heuristic to be used by the search.",
            "heuristics::blind_heuristic()"),
        Argument(
            "report_epsilon",
            "Algorithms will report the current initial state objective value "
            "to stdout if it changed by more than this threshold.",
            "1e-4"),
        Argument(
            "report_enabled",
            "Whether the algorithm should report its progress.",
            "true"),
        Argument(
            "policy_file",
            "Name of the file in which the policy returned by the algorithm is "
            "written.",
            "\"sas_policy\""),
        Argument(
            "discard_policy",
            "Whether to skip writing the policy to disk.",
            "false"),
        Argument(
            "print_fact_names",
            "Determines the way in which state facts are written to the policy "
            "output file. If true, they are printed using the fact names of "
            "the probabilistic SAS input file. Otherwise, each fact is printed "
            "as v -> d, where v is the index of the variable of the fact and d "
            "is the index of the value of the fact.",
            "true"),
        get_log_arguments());
}

} // namespace probfd::cli::solvers
