#include "probfd_cli/heuristics/additive_cartesian_heuristic.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd_cli/heuristics/task_dependent_heuristic_options.h"

#include "probfd/heuristics/additive_cartesian_heuristic.h"

#include "downward_cli/utils/logging_options.h"

using namespace downward;
using namespace probfd;
using namespace probfd::cartesian_abstractions;
using namespace probfd::heuristics;

using namespace probfd::cli::heuristics;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class AdditiveCartesianHeuristicFactoryFeature
    : public SharedFunctionFeature<
          TaskHeuristicFactory,
          make_shared_from_arg_tuples<
              AdditiveCartesianHeuristicFactory,
              std::vector<std::shared_ptr<SubtaskGenerator>>,
              std::shared_ptr<FlawGeneratorFactory>,
              std::shared_ptr<SplitSelectorFactory>,
              int,
              int,
              utils::FSeconds,
              bool,
              downward::cli::utils::LogArgs>> {
public:
    AdditiveCartesianHeuristicFactoryFeature()
        : FunctionFeature(
              "cegar_heuristic",
              Argument(
                  "subtasks",
                  "subtask generators",
                  "[cartesian_abstractions::cegar_landmarks(), "
                  "cartesian_abstractions::cegar_goals()]"),
              Argument(
                  "flaw_generator_factory",
                  "factory for the flaw generation algorithm used in the "
                  "refinement "
                  "loop",
                  "cartesian_abstractions::flaws_ilao()"),
              Argument(
                  "split_selector_factory",
                  "factory for the split selection algorithm used in the "
                  "refinement "
                  "loop",
                  "cartesian_abstractions::max_refined()"),
              Argument(
                  "max_states",
                  "maximum sum of abstract states over all abstractions",
                  "infinity"),
              Argument(
                  "max_transitions",
                  "maximum sum of real transitions (excluding self-loops) over "
                  " all abstractions",
                  "1'000'000"),
              Argument(
                  "max_time",
                  "maximum time in seconds for building abstractions",
                  "infinity"),
              Argument(
                  "use_general_costs",
                  "allow negative costs in cost partitioning",
                  "true"),
              downward::cli::utils::get_log_arguments())
    {
        document_title("Additive Cartesian CEGAR heuristic");

        document_language_support("action costs", "supported");
        document_language_support("conditional effects", "not supported");
        document_language_support("axioms", "not supported");

        document_property("admissible", "yes");
        document_property("consistent", "yes");
        document_property("safe", "yes");
        document_property("preferred operators", "no");
    }
};
} // namespace

namespace probfd::cli::heuristics {

void add_additive_cartesian_heuristic_feature(RawRegistry& raw_registry)
{
    raw_registry
        .insert_feature_plugin<AdditiveCartesianHeuristicFactoryFeature>(
            "probfd",
            "heuristics");
}

} // namespace probfd::cli::heuristics
