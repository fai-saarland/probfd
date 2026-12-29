#include "probfd_cli/merge_and_shrink/prune_strategies/prune_strategy_alive.h"

#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/prune_strategies/prune_strategy_alive.h"

using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::prune_strategies;
using namespace downward;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class PruneStrategyAliveFeature
    : public SharedFunctionFeature<
          PruneStrategy,
          construct_shared<PruneStrategyAlive>> {
public:
    PruneStrategyAliveFeature()
        : FunctionFeature("prune_alive")
    {
        document_title("Alive states prune strategy");
        document_synopsis("This prune strategy keeps only alive states.");
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink::prune_strategies {

void add_prune_strategy_alive_feature(Registry& registry)
{
    registry.insert_feature_plugin<PruneStrategyAliveFeature>(
        "probfd",
        "merge_and_shrink");
}

} // namespace probfd::cli::merge_and_shrink