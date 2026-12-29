#include "probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_selector.h"

#include "probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "downward_cli/utils/logging_options.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_selector.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_selector.h"
#include "probfd/merge_and_shrink/merge_strategies/merge_strategy_sccs_selector.h"
#include "probfd/merge_and_shrink/merge_strategies/merge_tree_factory.h"
#include "probfd/merge_and_shrink/transition_system.h"

#include "downward/utils/markup.h"
#include "downward/utils/verbosity.h"

#include "probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_options.h"

using namespace std;
using namespace downward;
using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::merge_strategies;
using namespace probfd::cli::merge_and_shrink;
using namespace probfd::cli::merge_and_shrink::merge_strategies;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class MergeStrategyFactorySCCsSelectorFeature
    : public SharedFunctionFeature<
          MergeStrategyFactory,
          construct_shared<
              MergeStrategyFactorySCCsSelector,
              downward::utils::Verbosity,
              probfd::merge_and_shrink::merge_strategies::OrderOfSCCs,
              shared_ptr<MergeSelectorFactory>>> {
public:
    MergeStrategyFactorySCCsSelectorFeature()
        : FunctionFeature(
              "merge_sccs_selector",
              get_merge_strategy_arguments(),
              get_merge_strategy_sccs_arguments(),
              Argument(
                  "merge_selector",
                  "the fallback merge strategy to use if a stateless strategy "
                  "should "
                  "be used."))
    {
        document_title("Merge strategy SCCs-Selector");
        document_synopsis(
            "This merge strategy implements the algorithm described in the "
            "paper " +
            utils::format_conference_reference(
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

namespace probfd::cli::merge_and_shrink::merge_strategies {

void add_merge_strategy_factory_sccs_selector_feature(Registry& registry)
{
    registry.insert_feature_plugin<MergeStrategyFactorySCCsSelectorFeature>(
        "probfd",
        "merge_and_shrink");
}

} // namespace probfd::cli::merge_and_shrink
