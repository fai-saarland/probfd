#include "probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_precomputed.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_strategy_factory_precomputed.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_strategy_precomputed.h"
#include "probfd/merge_and_shrink/merge_strategies/merge_tree_factory.h"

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
class MergeStrategyFactoryPrecomputedFeature
    : public SharedFunctionFeature<
          MergeStrategyFactory,
          construct_shared<
              MergeStrategyFactoryPrecomputed,
              downward::utils::Verbosity,
              shared_ptr<MergeTreeFactory>>> {
public:
    MergeStrategyFactoryPrecomputedFeature()
        : FunctionFeature(
              "merge_precomputed",
              get_merge_strategy_arguments(),
              Argument("merge_tree", "The precomputed merge tree."))
    {
        document_title("Precomputed merge strategy");
        document_synopsis(
            "This merge strategy has a precomputed merge tree. Note that this "
            "merge strategy does not take into account the current state of "
            "the factored transition system. This also means that this merge "
            "strategy relies on the factored transition system being "
            "synchronized "
            "with this merge tree, i.e. all merges are performed exactly as "
            "given "
            "by the merge tree.");

        document_note(
            "Note",
            "An example of a precomputed merge startegy is a linear merge "
            "strategy, "
            "which can be obtained using:\n"
            "{{{\n"
            "merge_strategy=merge_precomputed(merge_tree=linear(<variable_"
            "order>))"
            "\n}}}");
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink::merge_strategies {

void add_merge_strategy_factory_precomputed_feature(Registry& registry)
{
    registry.insert_feature_plugin<MergeStrategyFactoryPrecomputedFeature>(
        "probfd",
        "merge_and_shrink");
}

} // namespace probfd::cli::merge_and_shrink
