#include "downward_cli/merge_and_shrink/merge_and_shrink_algorithm_options.h"

#include "language/bindings/argument.h"

#include "downward/merge_and_shrink/types.h"

#include "downward/utils/log_proxy.h"
#include "downward/utils/math.h"

#include <vector>

using namespace std;
using namespace downward::merge_and_shrink;

using namespace language;
using namespace language::bindings;

namespace downward::cli::merge_and_shrink {

ArgumentGroup<std::tuple_size_v<MergeAndShrinkAlgorithmArgs>>
get_merge_and_shrink_algorithm_arguments()
{
    return join_arguments(
        Argument(
            "merge_strategy",
            "See detailed documentation for merge strategies. "
            "We currently recommend SCC-DFP, which can be achieved using "
            "{{{merge_strategy=merge_sccs(order_of_sccs=topological,merge_"
            "selector="
            "score_based_filtering(scoring_functions=[goal_relevance,dfp,total_"
            "order"
            "]))}}}"),
        Argument(
            "shrink_strategy",
            "See detailed documentation for shrink strategies. "
            "We currently recommend non-greedy shrink_bisimulation, which can "
            "be "
            "achieved using "
            "{{{shrink_strategy=shrink_bisimulation(greedy=false)}}}"),
        Argument(
            "label_reduction",
            "See detailed documentation for labels. There is currently only "
            "one 'option' to use label_reduction, which is "
            "{{{label_reduction=exact}}} "
            "Also note the interaction with shrink strategies."),
        Argument(
            "prune_unreachable_states",
            "If true, prune abstract states unreachable from the initial "
            "state.",
            "true"),
        Argument(
            "prune_irrelevant_states",
            "If true, prune abstract states from which no goal state can be "
            "reached.",
            "true"),
        get_transition_system_size_limit_arguments(),
        Argument(
            "main_loop_max_time",
            "A limit in seconds on the runtime of the main loop of the "
            "algorithm. "
            "If the limit is exceeded, the algorithm terminates, potentially "
            "returning a factored transition system with several factors. Also "
            "note that the time limit is only checked between transformations "
            "of the main loop, but not during, so it can be exceeded if a "
            "transformation is runtime-intense.",
            "infinity"));
}

ArgumentGroup<std::tuple_size_v<TransitionSystemSizeLimitArgs>>
get_transition_system_size_limit_arguments()
{
    return join_arguments(
        Argument(
            "max_states",
            "maximum transition system size allowed at any time point.",
            "-1"),
        Argument(
            "max_states_before_merge",
            "maximum transition system size allowed for two transition systems "
            "before being merged to form the synchronized product.",
            "-1"),
        Argument(
            "threshold_before_merge",
            "If a transition system, before being merged, surpasses this soft "
            "transition system size limit, the shrink strategy is called to "
            "possibly shrink the transition system.",
            "-1"));
}

} // namespace downward::cli::merge_and_shrink
