#include "probfd_cli/merge_and_shrink/prune_strategies/prune_strategy_sequential.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/prune_strategies/prune_strategy_sequential.h"

#include <memory>
#include <vector>

using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::prune_strategies;
using namespace downward;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class PruneStrategySequentialFeature
    : public SharedFunctionFeature<
          PruneStrategy,
          construct_shared<
              PruneStrategySequential,
              std::vector<std::shared_ptr<PruneStrategy>>>> {
public:
    PruneStrategySequentialFeature()
        : FunctionFeature(
              "prune_sequential",
              Argument(
                  "prune_strategies",
                  "The prune strategies that are applied one after the "
                  "other."))
    {
        document_title("Sequential prune strategy");
        document_synopsis(
            "This prune strategy applies the given prune strategies one after "
            "the other. Each prune strategy considers the states pruned by "
            "the previous ones as removed.");
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink::prune_strategies {

void add_prune_strategy_sequential_feature(Registry& registry)
{
    registry.insert_feature_plugin<PruneStrategySequentialFeature>(
        "probfd",
        "merge_and_shrink");
}

} // namespace probfd::cli::merge_and_shrink::prune_strategies
