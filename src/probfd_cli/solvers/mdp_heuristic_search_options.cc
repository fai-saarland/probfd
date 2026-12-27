#include "probfd_cli/solvers/mdp_heuristic_search_options.h"

#include "language/bindings/argument.h"

#include "probfd_cli/naming_conventions.h"

#include "probfd_cli/solvers/mdp_solver_options.h"

#include "probfd/solvers/mdp_heuristic_search.h"

#include "probfd/bisimulation/types.h"

#include <memory>
#include <string>
#include <type_traits>
#include <utility>

using namespace language;
using namespace language::bindings;

namespace probfd::cli::solvers {

namespace {
Argument get_fret_on_policy_argument()
{
    return Argument(
        "fret_on_policy",
        "Whether FRET should be used on the greedy policy graph or on the "
        "whole value graph.",
        "true");
}
} // namespace

template <bool Bisimulation, bool Fret>
ArgumentGroup<std::tuple_size_v<MDPHeuristicSearchBaseArgs<Bisimulation, Fret>>>
get_mdp_hs_base_arguments()
{
    return join_arguments(
        Argument(
            "convergence_epsilon",
            "The tolerance for convergence checks.",
            "10e-4"),
        Argument(
            "dual_bounds",
            "Specifies whether the algorithm should use an upper-bounding "
            "value function as well. In this case, convergence checks are made "
            "by comparing whether the lower and upper bounding value functions "
            "are epsilon-close to each other.",
            "false"),
        Argument(
            "policy",
            "The tie-breaking strategy to use when selecting a greedy policy.",
            add_mdp_type_to_qualified_option<Bisimulation, Fret>(
                {"policy_pickers", "arbitrary_policy_tiebreaker()"})));
}

template <bool Bisimulation, bool Fret>
ArgumentGroup<std::tuple_size_v<MDPHeuristicSearchArgs<Bisimulation, Fret>>>
get_mdp_hs_arguments()
{
    if constexpr (Fret) {
        return join_arguments(
            get_mdp_hs_base_arguments<Bisimulation, Fret>(),
            get_fret_on_policy_argument());
    } else {
        return get_mdp_hs_base_arguments<Bisimulation, Fret>();
    }
}

template ArgumentGroup<
    std::tuple_size_v<MDPHeuristicSearchBaseArgs<true, true>>>
get_mdp_hs_base_arguments<true, true>();
template ArgumentGroup<
    std::tuple_size_v<MDPHeuristicSearchBaseArgs<true, false>>>
get_mdp_hs_base_arguments<true, false>();
template ArgumentGroup<
    std::tuple_size_v<MDPHeuristicSearchBaseArgs<false, true>>>
get_mdp_hs_base_arguments<false, true>();
template ArgumentGroup<
    std::tuple_size_v<MDPHeuristicSearchBaseArgs<false, false>>>
get_mdp_hs_base_arguments<false, false>();

template ArgumentGroup<std::tuple_size_v<MDPHeuristicSearchArgs<true, true>>>
get_mdp_hs_arguments<true, true>();
template ArgumentGroup<std::tuple_size_v<MDPHeuristicSearchArgs<true, false>>>
get_mdp_hs_arguments<true, false>();
template ArgumentGroup<std::tuple_size_v<MDPHeuristicSearchArgs<false, true>>>
get_mdp_hs_arguments<false, true>();
template ArgumentGroup<std::tuple_size_v<MDPHeuristicSearchArgs<false, false>>>
get_mdp_hs_arguments<false, false>();

} // namespace probfd::cli::solvers
