#include "probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_probabilistic_bisimulation.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/shrink_strategies/shrink_strategy_probabilistic_bisimulation.h"

#include "probfd/merge_and_shrink/transition_system.h"

#include "downward/utils/log_proxy.h"

using namespace std;
using namespace downward;
using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::shrink_strategies;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class ShrinkProbabilisticBisimulationFeature
    : public SharedFunctionFeature<
          ShrinkStrategy,
          construct_shared<
              ShrinkStrategyProbabilisticBisimulation,
              ShrinkStrategyProbabilisticBisimulation::AtLimit,
              bool>> {
public:
    ShrinkProbabilisticBisimulationFeature()
        : FunctionFeature(
              "shrink_probabilistic_bisimulation",
              Argument(
                  "at_limit",
                  "what to do when the size limit is hit",
                  "probfd::merge_and_shrink::"
                  "ShrinkStrategyProbabilisticBisimulation::AtLimit::return"),
              Argument(
                  "require_goal_distances",
                  "whether goal distances are required",
                  "true"))
    {
        document_title("Probabilistic Bisimulation-based shrink strategy");
        document_synopsis(
            "Computes a probabilistic bisimulation over the induced "
            "probabilistic transition system and emits the corresponding "
            "abstraction mapping. This strategy is not exact.");
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink::shrink_strategies {

void add_shrink_strategy_probabilistic_bisimulation_feature(Registry& registry)
{
    registry.insert_feature_plugin<ShrinkProbabilisticBisimulationFeature>(
        "probfd",
        "merge_and_shrink");

    registry.insert_enum_information<
        ShrinkStrategyProbabilisticBisimulation::AtLimit>(
        {"probfd",
         "merge_and_shrink",
         "ShrinkStrategyProbabilisticBisimulation",
         "AtLimit"},
        {{"return", "stop without refining the equivalence class further"},
         {"use_up",
          "continue refining the equivalence class until "
          "the size limit is hit"}});
}

} // namespace probfd::cli::merge_and_shrink
