#include "probfd_cli/heuristics/gzocp_heuristic.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/utils/rng_options.h"

#include "probfd_cli/heuristics/task_dependent_heuristic_options.h"

#include "probfd/heuristics/gzocp_heuristic.h"

using namespace downward;
using namespace probfd;
using namespace probfd::pdbs;
using namespace probfd::heuristics;
using namespace probfd::cost_partitioning;

using namespace probfd::cli::heuristics;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::utils::get_rng_arguments;

namespace {
class GZOCPHeuristicFactoryFeature
    : public SharedFunctionFeature<
          TaskHeuristicFactory,
          make_shared_from_arg_tuples<
              GZOCPHeuristicFactory,
              std::shared_ptr<PatternCollectionGenerator>,
              std::shared_ptr<PatternCollectionSorterFactory>,
              TaskDependentHeuristicArgs>> {
public:
    GZOCPHeuristicFactoryFeature()
        : FunctionFeature(
              "gzocp_heuristic",
              Argument(
                  "patterns",
                  "The pattern generation algorithm to construct the "
                  "projections.",
                  "pdbs::classical_generator("
                  "generator=downward::pdbs::systematic(pattern_max_size=2))"),
              Argument(
                  "order",
                  "The order in which the projections are considered.",
                  "cost_partitioning::pattern_collection_sorter_random()"),
              get_task_dependent_heuristic_arguments())
    {
        document_title("Greedy Zero-One Operator Cost Partitioning Heuristic");
        document_synopsis(
            "This heuristic computes a greedy cost-partitioning estimate over "
            "a set of projections. The cost-partitioning assigns the full "
            "operator cost to the first projection in the sequence that is "
            "affected by it (induces a non-self-loop) and assigns a cost of "
            "zero for this operator for all subsequent projections.");
    }
};
} // namespace

namespace probfd::cli::heuristics {

void add_gzocp_heuristic_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<GZOCPHeuristicFactoryFeature>(
        "probfd",
        "heuristics");
}

} // namespace probfd::cli::heuristics
