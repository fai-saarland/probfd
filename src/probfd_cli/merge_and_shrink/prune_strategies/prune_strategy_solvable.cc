#include "probfd_cli/merge_and_shrink/prune_strategies/prune_strategy_solvable.h"

#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/prune_strategies/prune_strategy_solvable.h"

using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::prune_strategies;
using namespace downward;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class PruneStrategySolvableFeature
    : public SharedFunctionFeature<
          PruneStrategy,
          construct_shared<PruneStrategySolvable>> {
public:
    PruneStrategySolvableFeature()
        : FunctionFeature("prune_solvable")
    {
        document_title("Solvable states prune strategy");
        document_synopsis("This prune strategy keeps only solvable states.");
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink::prune_strategies {

void add_prune_strategy_solvable_feature(Registry& registry)
{
    registry.insert_feature_plugin<PruneStrategySolvableFeature>(
        "probfd",
        "merge_and_shrink");
}

} // namespace probfd::cli::merge_and_shrink