#include "probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_random.h"

#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/shrink_strategies/shrink_strategy_random.h"

#include "probfd/merge_and_shrink/factored_transition_system.h"
#include "probfd/merge_and_shrink/transition_system.h"

#include "probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_bucket_based_options.h"

using namespace std;
using namespace downward;
using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::shrink_strategies;
using namespace probfd::cli::merge_and_shrink;
using namespace probfd::cli::merge_and_shrink::shrink_strategies;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class ShrinkRandomFeature
    : public SharedFunctionFeature<
          ShrinkStrategy,
          construct_shared<
              ShrinkStrategyRandom,
              std::shared_ptr<downward::utils::RandomNumberGenerator>>> {
public:
    ShrinkRandomFeature()
        : FunctionFeature("shrink_random", get_bucket_based_shrink_arguments())
    {
        document_title("Random Shrink Strategy");
        document_synopsis(
            "This strategy picks states to shrink uniformly at random.");
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink::shrink_strategies {

void add_shrink_strategy_random_feature(Registry& registry)
{
    registry.insert_feature_plugin<ShrinkRandomFeature>(
        "probfd",
        "merge_and_shrink");
}

} // namespace probfd::cli::merge_and_shrink
