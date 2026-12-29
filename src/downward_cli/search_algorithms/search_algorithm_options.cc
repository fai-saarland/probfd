#include "downward_cli/search_algorithms/search_algorithm_options.h"

#include "downward_cli/operator_cost_options.h"

#include "downward_cli/utils/logging_options.h"
#include "downward_cli/utils/rng_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"

#include "downward/utils/log_proxy.h"

#include "downward/operator_cost.h"

using namespace std;

using namespace language;

namespace downward::cli {

/* TODO: merge this into add_options_to_feature when all search
         algorithms support pruning.

   Method doesn't belong here because it's only useful for certain derived
   classes.
   TODO: Figure out where it belongs and move it there. */

bindings::ArgumentGroup<tuple_size_v<SearchPruningArgs>>
get_search_pruning_arguments()
{
    return bindings::join_arguments(
        bindings::Argument(
            "pruning",
            "Pruning methods can prune or reorder the set of applicable "
            "operators in "
            "each state and thereby influence the number and order of "
            "successor states "
            "that are considered.",
            "pruning::null()"));
}

bindings::ArgumentGroup<tuple_size_v<SearchAlgorithmArgs>>
get_search_algorithm_arguments(const string& description)
{
    return bindings::join_arguments(
        get_cost_type_arguments(),
        bindings::Argument(
            "bound",
            "exclusive depth bound on g-values. Cutoffs are always performed "
            "according to "
            "the real cost, regardless of the cost_type parameter",
            "infinity"),
        bindings::Argument(
            "max_time",
            "maximum time in seconds the search is allowed to run for. The "
            "timeout is only checked after each complete search step "
            "(usually a node expansion), so the actual runtime can be "
            "arbitrarily longer. Therefore, this parameter should not be used "
            "for time-limiting "
            "experiments. Timed-out searches are treated as failed searches, "
            "just like incomplete search algorithms that exhaust their search "
            "space.",
            "infinity"),
        bindings::Argument(
            "description",
            "description used to identify search algorithm in logs",
            format("\"{}\"", description)),
        utils::get_log_arguments());
}

/* Method doesn't belong here because it's only useful for certain derived
   classes.
   TODO: Figure out where it belongs and move it there. */
bindings::ArgumentGroup<std::tuple_size_v<SuccessorsOrderArgs>>
get_successors_order_arguments()
{
    return bindings::join_arguments(
        bindings::Argument(
            "randomize_successors",
            "randomize the order in which successors are generated",
            "false"),
        bindings::Argument(
            "preferred_successors_first",
            "consider preferred operators first",
            "false"),
        utils::get_rng_arguments());
}

void document_successors_order_notes(bindings::Feature& feature)
{
    feature.document_note(
        "Successor ordering",
        "When using randomize_successors=true and "
        "preferred_successors_first=true, randomization happens before "
        "preferred operators are moved to the front.");
}

} // namespace downward::cli