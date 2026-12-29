#include "probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_stateless.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_strategy_factory_stateless.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_selector.h"
#include "probfd/merge_and_shrink/merge_strategies/merge_strategy_stateless.h"

#include "probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_options.h"

using namespace std;
using namespace downward;
using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::merge_strategies;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using namespace probfd::cli::merge_and_shrink;
using namespace probfd::cli::merge_and_shrink::merge_strategies;

namespace {
class MergeStrategyFactoryStatelessFeature
    : public SharedFunctionFeature<
          MergeStrategyFactory,
          construct_shared<
              MergeStrategyFactoryStateless,
              downward::utils::Verbosity,
              shared_ptr<MergeSelectorFactory>>> {
public:
    MergeStrategyFactoryStatelessFeature()
        : FunctionFeature(
              "merge_stateless",
              get_merge_strategy_arguments(),
              Argument("merge_selector", "The merge selector to be used."))
    {
        document_title("Stateless merge strategy");
        document_synopsis(
            "This merge strategy has a merge selector, which computes the next "
            "merge only depending on the current state of the factored "
            "transition "
            "system, not requiring any additional information.");

        document_note(
            "Note",
            "Examples include the DFP merge strategy, which can be obtained "
            "using:\n"
            "{{{\n"
            "merge_strategy=merge_stateless(merge_selector=score_based_"
            "filtering("
            "scoring_functions=[goal_relevance,dfp,total_order(<order_option>))"
            "]))"
            "\n}}}\n"
            "and the (dynamic/score-based) MIASM strategy, which can be "
            "obtained "
            "using:\n"
            "{{{\n"
            "merge_strategy=merge_stateless(merge_selector=score_based_"
            "filtering("
            "scoring_functions=[sf_miasm(<shrinking_options>),total_order(<"
            "order_option>)]"
            "\n}}}");
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink::merge_strategies {

void add_merge_strategy_factory_stateless_feature(Registry& registry)
{
    registry.insert_feature_plugin<MergeStrategyFactoryStatelessFeature>(
        "probfd",
        "merge_and_shrink");
}

} // namespace probfd::cli::merge_and_shrink
