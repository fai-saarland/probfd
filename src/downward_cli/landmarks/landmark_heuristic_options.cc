#include "downward_cli/landmarks/landmark_heuristic_options.h"

#include "downward_cli/heuristics/heuristic_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"

#include "downward/landmarks/landmark_factory.h"

#include "downward/utils/markup.h"

using namespace std;
using namespace downward::landmarks;

using namespace language;

namespace downward::cli::landmarks {

bindings::ArgumentGroup<std::tuple_size_v<LandmarkHeuristicArgs>>
get_landmark_heuristic_arguments(const string& description)
{
    return bindings::join_arguments(
        bindings::Argument(
            "lm_factory",
            "the set of landmarks to use for this heuristic. "
            "The set of landmarks can be specified here, "
            "or predefined (see LandmarkFactory)."),
        bindings::Argument(
            "pref",
            "enable preferred operators (see note below)",
            "false"),
        bindings::Argument("prog_goal", "Use goal progression.", "true"),
        bindings::Argument(
            "prog_gn",
            "Use greedy-necessary ordering progression.",
            "true"),
        bindings::Argument(
            "prog_r",
            "Use reasonable ordering progression.",
            "true"),
        get_heuristic_arguments(description));
}

void document_landmark_heuristic_notes(bindings::Feature& feature)
{
    feature.document_synopsis(
        "Landmark progression is implemented according to the following "
        "paper:" +
        utils::format_conference_reference(
            {"Clemens Büchner",
             "Thomas Keller",
             "Salomé Eriksson",
             "Malte Helmert"},
            "Landmarks Progression in Heuristic Search",
            "https://ai.dmi.unibas.ch/papers/buechner-et-al-icaps2023.pdf",
            "Proceedings of the Thirty-Third International Conference on "
            "Automated Planning and Scheduling (ICAPS 2023)",
            "70-79",
            "AAAI Press",
            "2023"));
    feature.document_property(
        "preferred operators",
        "yes (if enabled; see ``pref`` option)");
}

} // namespace downward::cli::landmarks
