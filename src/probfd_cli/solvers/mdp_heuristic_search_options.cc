#include "probfd_cli/solvers/mdp_heuristic_search_options.h"

#include "language/plugins/plugin.h"

#include "probfd_cli/naming_conventions.h"

#include "probfd_cli/solvers/mdp_solver_options.h"

#include "probfd/solvers/mdp_heuristic_search.h"

#include "probfd/bisimulation/types.h"

#include <memory>
#include <string>
#include <type_traits>
#include <utility>

using namespace language;
using namespace language::plugins;

namespace probfd::cli::solvers {

template <bool Bisimulation, bool Fret>
void add_mdp_hs_base_options_to_feature(Feature& feature)
{
    feature.add_option<value_t>(
        "convergence_epsilon",
        "The tolerance for convergence checks.",
        "10e-4");
    feature.add_option<bool>(
        "dual_bounds",
        "Specifies whether the algorithm should use an upper-bounding value "
        "function as well. In this case, convergence checks are made by "
        "comparing whether the lower and upper bounding value functions are "
        "epsilon-close to each other.",
        "false");
    feature.add_option<std::shared_ptr<PolicyPickerType<Bisimulation, Fret>>>(
        "policy",
        "The tie-breaking strategy to use when selecting a greedy policy.",
        add_mdp_type_to_option<Bisimulation, Fret>(
            "arbitrary_policy_tiebreaker()"));
}

template <bool Bisimulation, bool Fret>
void add_mdp_hs_options_to_feature(Feature& feature)
{
    add_mdp_hs_base_options_to_feature<Bisimulation, Fret>(feature);

    if constexpr (Fret) {
        feature.add_option<bool>(
            "fret_on_policy",
            "Whether FRET should be used on the greedy policy graph or on the "
            "whole value graph.",
            "true");
    }
}

template void add_mdp_hs_base_options_to_feature<true, true>(Feature& feature);
template void add_mdp_hs_base_options_to_feature<true, false>(Feature& feature);
template void add_mdp_hs_base_options_to_feature<false, true>(Feature& feature);
template void
add_mdp_hs_base_options_to_feature<false, false>(Feature& feature);

template void add_mdp_hs_options_to_feature<true, true>(Feature& feature);
template void add_mdp_hs_options_to_feature<true, false>(Feature& feature);
template void add_mdp_hs_options_to_feature<false, true>(Feature& feature);
template void add_mdp_hs_options_to_feature<false, false>(Feature& feature);

} // namespace probfd::cli::solvers
