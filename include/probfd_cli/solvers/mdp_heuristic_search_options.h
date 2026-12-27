#ifndef PROBFD_CLI_SOLVERS_MDP_HEURISTIC_SEARCH_H
#define PROBFD_CLI_SOLVERS_MDP_HEURISTIC_SEARCH_H

#include "probfd_cli/solvers/mdp_heuristic_search_options_fwd.h"

#include "language/bindings/argument.h"

namespace probfd::cli::solvers {

template <bool Bisimulation, bool Fret>
language::bindings::ArgumentGroup<
    std::tuple_size_v<MDPHeuristicSearchBaseArgs<Bisimulation, Fret>>>
get_mdp_hs_base_arguments();

template <bool Bisimulation, bool Fret>
language::bindings::ArgumentGroup<
    std::tuple_size_v<MDPHeuristicSearchArgs<Bisimulation, Fret>>>
get_mdp_hs_arguments();

// Explicit instantiation declarations
extern template language::bindings::ArgumentGroup<
    std::tuple_size_v<MDPHeuristicSearchBaseArgs<true, true>>>
get_mdp_hs_base_arguments<true, true>();
extern template language::bindings::ArgumentGroup<
    std::tuple_size_v<MDPHeuristicSearchBaseArgs<true, false>>>
get_mdp_hs_base_arguments<true, false>();
extern template language::bindings::ArgumentGroup<
    std::tuple_size_v<MDPHeuristicSearchBaseArgs<false, true>>>
get_mdp_hs_base_arguments<false, true>();
extern template language::bindings::ArgumentGroup<
    std::tuple_size_v<MDPHeuristicSearchBaseArgs<false, false>>>
get_mdp_hs_base_arguments<false, false>();

extern template language::bindings::ArgumentGroup<
    std::tuple_size_v<MDPHeuristicSearchArgs<true, true>>>
get_mdp_hs_arguments<true, true>();
extern template language::bindings::ArgumentGroup<
    std::tuple_size_v<MDPHeuristicSearchArgs<true, false>>>
get_mdp_hs_arguments<true, false>();
extern template language::bindings::ArgumentGroup<
    std::tuple_size_v<MDPHeuristicSearchArgs<false, true>>>
get_mdp_hs_arguments<false, true>();
extern template language::bindings::ArgumentGroup<
    std::tuple_size_v<MDPHeuristicSearchArgs<false, false>>>
get_mdp_hs_arguments<false, false>();

} // namespace probfd::cli::solvers

#endif // CLI_SOLVERS_MDP_HEURISTIC_SEARCH_H
