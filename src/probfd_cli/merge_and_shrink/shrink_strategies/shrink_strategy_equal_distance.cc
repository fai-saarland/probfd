#include "probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_equal_distance.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_bucket_based_options.h"

#include "probfd/merge_and_shrink/shrink_strategies/shrink_strategy_equal_distance.h"

#include "probfd/merge_and_shrink/transition_system.h"

#include "downward/utils/log_proxy.h"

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
class ShrinkStrategyEqualDistanceFeature
    : public SharedFunctionFeature<
          ShrinkStrategy,
          construct_shared<
              ShrinkStrategyEqualDistance,
              std::shared_ptr<downward::utils::RandomNumberGenerator>,
              ShrinkStrategyEqualDistance::Priority>> {
public:
    ShrinkStrategyEqualDistanceFeature()
        : FunctionFeature(
              "shrink_equal_distance",
              get_bucket_based_shrink_arguments(),
              Argument(
                  "priority",
                  "in which direction the distance based shrink priority is "
                  "ordered",
                  "probfd::merge_and_shrink::ShrinkStrategyEqualDistance::"
                  "Priority::low"))
    {
        document_title("distance-preserving shrink strategy");

        document_note(
            "Note",
            "The strategy first partitions all states according to their "
            "h-values. States sorted last are shrinked together until reaching "
            "max_states.");
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink::shrink_strategies {

void add_shrink_strategy_equal_distance_feature(Registry& registry)
{
    registry.insert_feature_plugin<ShrinkStrategyEqualDistanceFeature>(
        "probfd",
        "merge_and_shrink");

    registry.insert_enum_information<ShrinkStrategyEqualDistance::Priority>(
        {"probfd",
         "merge_and_shrink",
         "ShrinkStrategyEqualDistance",
         "Priority"},
        {{"high", "prefer shrinking states with high value"},
         {"low", "prefer shrinking states with low value"}});
}

} // namespace probfd::cli::merge_and_shrink
