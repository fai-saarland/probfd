#include "probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_bisimulation.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/shrink_strategies/shrink_strategy_bisimulation.h"

#include "probfd/merge_and_shrink/distances.h"
#include "probfd/merge_and_shrink/transition_system.h"

#include "downward/utils/log_proxy.h"
#include "downward/utils/markup.h"

#include <deque>
#include <memory>

using namespace std;
using namespace downward;
using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::shrink_strategies;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class ShrinkBisimulationFeature
    : public SharedFunctionFeature<
          ShrinkStrategy,
          construct_shared<
              ShrinkStrategyBisimulation,
              ShrinkStrategyBisimulation::AtLimit,
              bool>> {
public:
    ShrinkBisimulationFeature()
        : FunctionFeature(
              "shrink_bisimulation",
              Argument(
                  "at_limit",
                  "what to do when the size limit is hit",
                  "probfd::merge_and_shrink::ShrinkStrategyBisimulation::"
                  "AtLimit::return"),
              Argument(
                  "require_goal_distances",
                  "whether goal distances are required",
                  "true"))
    {
        document_title("Bismulation based shrink strategy");
        document_synopsis(
            "This shrink strategy implements the algorithm described in"
            " the paper:" +
            utils::format_conference_reference(
                {"Raz Nissim", "Joerg Hoffmann", "Malte Helmert"},
                "Computing Perfect Heuristics in Polynomial Time: On "
                "Bisimulation"
                " and Merge-and-Shrink Abstractions in Optimal Planning.",
                "https://ai.dmi.unibas.ch/papers/nissim-et-al-ijcai2011.pdf",
                "Proceedings of the Twenty-Second International Joint "
                "Conference"
                " on Artificial Intelligence (IJCAI 2011)",
                "1983-1990",
                "AAAI Press",
                "2011"));
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink::shrink_strategies {

void add_shrink_strategy_bisimulation_feature(Registry& registry)
{
    registry.insert_feature_plugin<ShrinkBisimulationFeature>(
        "probfd",
        "merge_and_shrink");

    registry.insert_enum_information<ShrinkStrategyBisimulation::AtLimit>(
        {"probfd", "merge_and_shrink", "ShrinkStrategyBisimulation", "AtLimit"},
        {{"return", "stop without refining the equivalence class further"},
         {"use_up",
          "continue refining the equivalence class until "
          "the size limit is hit"}});
}

} // namespace probfd::cli::merge_and_shrink
