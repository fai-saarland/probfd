#include "probfd_cli/merge_and_shrink/prune_strategies/prune_strategy_reachable.h"

#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/prune_strategies/prune_strategy_sequential.h"

using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::prune_strategies;
using namespace downward;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class PruneStrategyReachableFeature
    : public SharedFunctionFeature<
          PruneStrategy,
          create_prune_strategy_reachable> {
public:
    PruneStrategyReachableFeature()
        : FunctionFeature("prune_reachable")
    {
        document_title("Reachable states prune strategy");
        document_synopsis(
            "This prune strategy keeps only states that are forward-reachable "
            "from the initial state.");
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink::prune_strategies {

void add_prune_strategy_reachable_feature(Registry& registry)
{
    registry.insert_feature_plugin<PruneStrategyReachableFeature>(
        "probfd",
        "merge_and_shrink");
}

} // namespace probfd::cli::merge_and_shrink::prune_strategies