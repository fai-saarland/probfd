#include "probfd_cli/merge_and_shrink/prune_strategy_solvable.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd/merge_and_shrink/prune_strategy_solvable.h"

using namespace probfd::merge_and_shrink;
using namespace downward;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class PruneStrategySolvableFeature
    : public SharedFunctionFeature<
          PruneStrategy,
          make_shared_from_arg_tuples<PruneStrategySolvable>> {
public:
    PruneStrategySolvableFeature()
        : FunctionFeature("prune_solvable")
    {
        document_title("Solvable states prune strategy");
        document_synopsis("This prune strategy keeps only solvable states.");
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink {

void add_prune_strategy_solvable_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<PruneStrategySolvableFeature>(
        "probfd",
        "merge_and_shrink");
}

} // namespace probfd::cli::merge_and_shrink