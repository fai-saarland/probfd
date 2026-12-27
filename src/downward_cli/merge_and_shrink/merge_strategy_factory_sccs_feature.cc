#include "downward_cli/merge_and_shrink/merge_strategy_factory_sccs_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/merge_and_shrink/merge_strategy_options.h"

#include "downward/merge_and_shrink/merge_strategy_factory_sccs.h"

#include "downward/utils/logging.h"
#include "downward/utils/markup.h"

using namespace std;
using namespace downward::merge_and_shrink;
using namespace downward::utils;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::merge_and_shrink::get_merge_strategy_arguments;
using downward::cli::merge_and_shrink::MergeStrategyArgs;

namespace {
class MergeStrategyFactorySCCsFeature
    : public SharedFunctionFeature<
          MergeStrategyFactory,
          make_shared_from_arg_tuples<
              MergeStrategyFactorySCCs,
              MergeStrategyArgs,
              OrderOfSCCs,
              shared_ptr<MergeSelector>>> {
public:
    MergeStrategyFactorySCCsFeature()
        : FunctionFeature(
              "merge_sccs",
              get_merge_strategy_arguments(),
              Argument(
                  "order_of_sccs",
                  "how the SCCs should be ordered",
                  "downward::merge_and_shrink::OrderOfSCCs::topological"),
              Argument("merge_selector", "the fallback merge strategy to use."))
    {
        document_title("Merge strategy SSCs");
        document_synopsis(
            "This merge strategy implements the algorithm described in the "
            "paper " +
            format_conference_reference(
                {"Silvan Sievers", "Martin Wehrle", "Malte Helmert"},
                "An Analysis of Merge Strategies for Merge-and-Shrink "
                "Heuristics",
                "https://ai.dmi.unibas.ch/papers/sievers-et-al-icaps2016.pdf",
                "Proceedings of the 26th International Conference on Planning "
                "and "
                "Scheduling (ICAPS 2016)",
                "2358-2366",
                "AAAI Press",
                "2016") +
            "In a nutshell, it computes the maximal SCCs of the causal graph, "
            "obtaining a partitioning of the task's variables. Every such "
            "partition is then merged individually, using the specified "
            "fallback "
            "merge strategy, considering the SCCs in a configurable order. "
            "Afterwards, all resulting composite abstractions are merged to "
            "form "
            "the final abstraction, again using the specified fallback merge "
            "strategy and the configurable order of the SCCs.");
    }
};
} // namespace

namespace downward::cli::merge_and_shrink {

void add_merge_strategy_factory_sccs_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<MergeStrategyFactorySCCsFeature>(
        "downward",
        "merge_and_shrink");

    raw_registry.insert_enum_information<OrderOfSCCs>(
        {"downward", "merge_and_shrink", "OrderOfSCCs"},
        {{"topological",
          "according to the topological ordering of the directed graph "
          "where each obtained SCC is a 'supervertex'"},
         {"reverse_topological",
          "according to the reverse topological ordering of the directed "
          "graph where each obtained SCC is a 'supervertex'"},
         {"decreasing",
          "biggest SCCs first, using 'topological' as tie-breaker"},
         {"increasing",
          "smallest SCCs first, using 'topological' as tie-breaker"}});
}

} // namespace downward::cli::merge_and_shrink
