#ifndef PROBFD_CLI_SOLVERS_MDP_HEURISTIC_SEARCH_H
#define PROBFD_CLI_SOLVERS_MDP_HEURISTIC_SEARCH_H

#include "probfd_cli/solvers/mdp_heuristic_search_options_fwd.h"

namespace language::plugins {
class Feature;
} // namespace language::plugins

namespace probfd::cli::solvers {

template <bool Bisimulation, bool Fret>
void add_mdp_hs_base_options_to_feature(language::plugins::Feature& feature);

template <bool Bisimulation, bool Fret>
void add_mdp_hs_options_to_feature(language::plugins::Feature& feature);

// Explicit instantion declarations
extern template void add_mdp_hs_base_options_to_feature<true, true>(
    language::plugins::Feature& feature);
extern template void add_mdp_hs_base_options_to_feature<true, false>(
    language::plugins::Feature& feature);
extern template void add_mdp_hs_base_options_to_feature<false, true>(
    language::plugins::Feature& feature);
extern template void add_mdp_hs_base_options_to_feature<false, false>(
    language::plugins::Feature& feature);

extern template void
add_mdp_hs_options_to_feature<true, true>(language::plugins::Feature& feature);
extern template void
add_mdp_hs_options_to_feature<true, false>(language::plugins::Feature& feature);
extern template void
add_mdp_hs_options_to_feature<false, true>(language::plugins::Feature& feature);
extern template void add_mdp_hs_options_to_feature<false, false>(
    language::plugins::Feature& feature);

} // namespace probfd::cli::solvers

#endif // CLI_SOLVERS_MDP_HEURISTIC_SEARCH_H
