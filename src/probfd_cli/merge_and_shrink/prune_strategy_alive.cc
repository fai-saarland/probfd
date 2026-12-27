#include "probfd_cli/merge_and_shrink/prune_strategy_alive.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd/merge_and_shrink/prune_strategy_alive.h"

using namespace probfd::merge_and_shrink;
using namespace downward;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class PruneStrategyAliveFeature
    : public SharedFunctionFeature<
          PruneStrategy,
          make_shared_from_arg_tuples<PruneStrategyAlive>> {
public:
    PruneStrategyAliveFeature()
        : FunctionFeature("prune_alive")
    {
        document_title("Alive states prune strategy");
        document_synopsis("This prune strategy keeps only alive states.");
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink {

void add_prune_strategy_alive_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<PruneStrategyAliveFeature>(
        "probfd",
        "merge_and_shrink");
}

} // namespace probfd::cli::merge_and_shrink