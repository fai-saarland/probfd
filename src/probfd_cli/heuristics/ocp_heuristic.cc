#include "probfd_cli/heuristics/ocp_heuristic.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/lp/lp_solver_options.h"

#include "probfd/heuristics/ocp_heuristic.h"

using namespace downward;

using namespace probfd;
using namespace probfd::pdbs;
using namespace probfd::heuristics;

using namespace probfd::cli::heuristics;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {

class OptimalCostPartitioningHeuristicFactoryFeature
    : public SharedFunctionFeature<
          TaskHeuristicFactory,
          make_shared_from_arg_tuples<
              OCPHeuristicFactory,
              downward::cli::lp::LPSolverArgs,
              std::shared_ptr<PatternCollectionGenerator>>> {
public:
    OptimalCostPartitioningHeuristicFactoryFeature()
        : FunctionFeature(
              "ocp_heuristic",
              downward::cli::lp::get_lp_solver_argument(),
              Argument(
                  "patterns",
                  "The pattern generation algorithm to construct the "
                  "projections.",
                  "pdbs::classical_generator("
                  "generator=downward::pdbs::systematic(pattern_max_size=2))"))
    {
        document_title("Saturated Cost Partitioning Heuristic");
        document_synopsis(
            "This heuristic computes the optimal cost-partitioning heuristic "
            "over a set of projections.");

        downward::cli::lp::document_lp_solver_notes(*this);
    }
};

} // namespace

namespace probfd::cli::heuristics {

void add_ocp_heuristic_feature(RawRegistry& raw_registry)
{
    raw_registry
        .insert_feature_plugin<OptimalCostPartitioningHeuristicFactoryFeature>(
            "probfd",
            "heuristics");
}

} // namespace probfd::cli::heuristics
