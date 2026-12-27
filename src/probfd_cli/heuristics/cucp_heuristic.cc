#include "probfd_cli/heuristics/cucp_heuristic.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd_cli/heuristics/task_dependent_heuristic_options.h"

#include "probfd/heuristics/cucp_heuristic.h"

using namespace downward;

using namespace probfd;
using namespace probfd::pdbs;
using namespace probfd::heuristics;

using namespace probfd::cli::heuristics;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class CUCPHeuristicFactoryFeature
    : public SharedFunctionFeature<
          TaskHeuristicFactory,
          make_shared_from_arg_tuples<
              CUCPHeuristicFactory,
              TaskDependentHeuristicArgs,
              std::shared_ptr<PatternCollectionGenerator>>> {
public:
    CUCPHeuristicFactoryFeature()
        : FunctionFeature(
              "cucp_heuristic",
              Argument(
                  "patterns",
                  "The pattern generation algorithm to construct the "
                  "projections.",
                  "pdbs::classical_generator("
                  "generator=downward::pdbs::systematic(pattern_max_size=2))"),
              get_task_dependent_heuristic_arguments())
    {
        document_title("Canonical Uniform Cost Partitioning Heuristic");
        document_synopsis(
            "This heuristic computes a uniform cost-partitioning estimate "
            "over a set of projections that only considers pattern affected by "
            "a given operator. "
            "Given n projections, every corresponding projection heuristic is "
            "constructed under the cost function that assigns each operator o "
            "the cost 1/m * c(o) if o affects the projection and 0 otherwise, "
            "where c(o) is the original operator cost of o according to the "
            "planning task and m is the number of total affected patterns. "
            "The estimate of a state is the sum over all estimates of these "
            "projection heuristics for this state.");
    }
};
} // namespace

namespace probfd::cli::heuristics {

void add_cucp_heuristic_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<CUCPHeuristicFactoryFeature>(
        "probfd",
        "heuristics");
}

} // namespace probfd::cli::heuristics
