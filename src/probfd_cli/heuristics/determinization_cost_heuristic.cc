#include "probfd_cli/heuristics/determinization_cost_heuristic.h"

#include "language/plugins/plugin.h"
#include "language/plugins/raw_registry.h"

#include "probfd/heuristics/determinization_cost_heuristic.h"

#include <downward/task_dependent_factory.h>

using namespace downward;

using namespace probfd;
using namespace probfd::heuristics;

using namespace language;
using namespace language::plugins;

namespace {
class DeterminizationHeuristicFactoryFeature
    : public SharedFunctionFeature<
          TaskHeuristicFactory,
          make_shared_from_arg_tuples<
              DeterminizationCostHeuristicFactory,
              std::shared_ptr<downward::TaskDependentFactory<Evaluator>>>> {
public:
    DeterminizationHeuristicFactoryFeature()
        : FunctionFeature("det")
    {
        document_title("Determinization-based Heuristic");
        document_synopsis(
            "This heuristic returns the estimate of a classical "
            "planning heuristic evaluated on the all-outcomes "
            "determinization of the planning task.");

        add_option<std::shared_ptr<downward::TaskDependentFactory<Evaluator>>>(
            "heuristic",
            "The classical planning heuristic.");
    }
};
} // namespace

namespace probfd::cli::heuristics {

void add_determinization_cost_heuristic_feature(RawRegistry& raw_registry)
{
    raw_registry
        .insert_feature_plugin<DeterminizationHeuristicFactoryFeature>();
}

} // namespace probfd::cli::heuristics
