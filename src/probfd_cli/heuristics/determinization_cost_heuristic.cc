#include "probfd_cli/heuristics/determinization_cost_heuristic.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd/heuristics/determinization_cost_heuristic.h"

#include <downward/task_dependent_factory.h>

using namespace downward;

using namespace probfd;
using namespace probfd::heuristics;

using namespace language;
using namespace language::bindings;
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
        : FunctionFeature(
              "determinization_heuristic",
              Argument("heuristic", "The classical planning heuristic."))
    {
        document_title("Determinization-based Heuristic");
        document_synopsis(
            "This heuristic returns the estimate of a classical "
            "planning heuristic evaluated on the all-outcomes "
            "determinization of the planning task.");
    }
};
} // namespace

namespace probfd::cli::heuristics {

void add_determinization_cost_heuristic_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<DeterminizationHeuristicFactoryFeature>(
        "probfd",
        "heuristics");
}

} // namespace probfd::cli::heuristics
