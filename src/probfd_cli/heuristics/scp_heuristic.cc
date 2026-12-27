#include "probfd_cli/heuristics/scp_heuristic.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/utils/rng_options.h"

#include "probfd_cli/heuristics/task_dependent_heuristic_options.h"

#include "probfd/heuristics/scp_heuristic.h"

using namespace downward;
using namespace utils;

using namespace probfd;
using namespace probfd::pdbs;
using namespace probfd::cost_partitioning;
using namespace probfd::heuristics;

using namespace probfd::cli::heuristics;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::utils::get_rng_arguments;

namespace {
class SCPHeuristicFactoryFeature
    : public SharedFunctionFeature<
          TaskHeuristicFactory,
          make_shared_from_arg_tuples<
              SCPHeuristicFactory,
              std::shared_ptr<PatternCollectionGenerator>,
              std::shared_ptr<PatternCollectionSorterFactory>,
              TaskDependentHeuristicArgs>> {
public:
    SCPHeuristicFactoryFeature()
        : FunctionFeature(
              "scp_heuristic",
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
        document_title("Saturated Cost Partitioning Heuristic");
        document_synopsis(
            "This heuristic computes a saturated cost-partitioning estimate "
            "over a set of projections. "
            "The construction algorithm maintains a running cost function that "
            "is initially the original cost function of the planning task. "
            "The projections are ordered and their projection heuristic under "
            "the running cost function are constructed in sequence. "
            "Once a projection heuristic is computed, its saturated costs are "
            "computed, i.e., the (unique) minimal operator costs such that the "
            "projection heuristic would not change. "
            "The saturated costs are then substracted from the running cost "
            "function. "
            "This process continues after all projection heuristics have been "
            "constructed. "
            "The estimate of a state is the sum over all projection heuristic "
            "estimates for this state.");
    }
};
} // namespace

namespace probfd::cli::heuristics {

void add_scp_heuristic_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<SCPHeuristicFactoryFeature>(
        "probfd",
        "heuristics");
}

} // namespace probfd::cli::heuristics
