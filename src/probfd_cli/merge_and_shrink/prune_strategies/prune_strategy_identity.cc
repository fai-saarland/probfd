#include "probfd_cli/merge_and_shrink/prune_strategies/prune_strategy_identity.h"

#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/prune_strategies/prune_strategy_identity.h"

using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::prune_strategies;
using namespace downward;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class PruneStrategyIdentityFeature
    : public SharedFunctionFeature<
          PruneStrategy,
          construct_shared<PruneStrategyIdentity>> {
public:
    PruneStrategyIdentityFeature()
        : FunctionFeature("prune_identity")
    {
        document_title("Identity prune strategy");
        document_synopsis("This prune strategy leaves the TS unchanged.");
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink::prune_strategies {

void add_prune_strategy_identity_feature(Registry& registry)
{
    registry.insert_feature_plugin<PruneStrategyIdentityFeature>(
        "probfd",
        "merge_and_shrink");
}

} // namespace probfd::cli::merge_and_shrink