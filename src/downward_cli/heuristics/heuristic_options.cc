#include "downward_cli/heuristics/heuristic_options.h"

#include "downward_cli/evaluators/evaluator_options.h"

#include "language/bindings/argument.h"

#include "downward/utils/log_proxy.h"

using namespace std;

using namespace language;
using namespace language::bindings;

namespace downward::cli {

ArgumentGroup<std::tuple_size_v<HeuristicArgs>>
get_heuristic_arguments(const string& description)
{
    return join_arguments(
        Argument(
            "transform",
            "Optional task transformation for the heuristic."
            " Currently, adapt_costs() and no_transform() are available.",
            "tasks::no_transform()"),
        Argument("cache_estimates", "cache heuristic estimates", "true"),
        get_evaluator_arguments(description));
}

} // namespace downward::cli