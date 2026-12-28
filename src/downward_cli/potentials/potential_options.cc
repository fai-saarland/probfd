#include "downward_cli/potentials/potential_options.h"

#include "downward_cli/heuristics/heuristic_options.h"

#include "downward_cli/lp/lp_solver_options.h"
#include "language/bindings/argument.h"
#include "language/bindings/feature.h"

#include "downward/utils/markup.h"

using namespace std;

using namespace language;

namespace downward::cli::potentials {

string get_admissible_potentials_reference()
{
    return "The algorithm is based on" +
           utils::format_conference_reference(
               {"Jendrik Seipp", "Florian Pommerening", "Malte Helmert"},
               "New Optimization Functions for Potential Heuristics",
               "https://ai.dmi.unibas.ch/papers/seipp-et-al-icaps2015.pdf",
               "Proceedings of the 25th International Conference on"
               " Automated Planning and Scheduling (ICAPS 2015)",
               "193-201",
               "AAAI Press",
               "2015");
}

bindings::ArgumentGroup<std::tuple_size_v<AdmissiblePotentialArgs>>
get_admissible_potentials_arguments(const string& description)
{
    return bindings::join_arguments(
        bindings::Argument(
            "max_potential",
            "Bound potentials by this number. Using the bound {{{infinity}}} "
            "disables the bounds. In some domains this makes the computation "
            "of "
            "weights unbounded in which case no weights can be extracted. "
            "Using "
            "very high weights can cause numerical instability in the LP "
            "solver, "
            "while using very low weights limits the choice of potential "
            "heuristics. For details, see the ICAPS paper cited above.",
            "1e8"),
        downward::cli::lp::get_lp_solver_argument(),
        get_heuristic_arguments(description));
}

void document_admissible_potentials_notes(bindings::Feature& feature)
{
    feature.document_language_support("action costs", "supported");
    feature.document_language_support("conditional effects", "not supported");
    feature.document_language_support("axioms", "not supported");
    feature.document_property("admissible", "yes");
    feature.document_property("consistent", "yes");
    feature.document_property("safe", "yes");
    feature.document_property("preferred operators", "no");
    downward::cli::lp::document_lp_solver_notes(feature);
}

} // namespace downward::cli::potentials
