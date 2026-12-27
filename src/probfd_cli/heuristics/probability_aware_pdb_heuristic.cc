#include "probfd_cli/heuristics/probability_aware_pdb_heuristic.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd_cli/heuristics/task_dependent_heuristic_options.h"

#include "probfd/heuristics/probability_aware_pdb_heuristic.h"

#include "downward_cli/utils/logging_options.h"

using namespace downward;
using namespace probfd;
using namespace probfd::pdbs;
using namespace probfd::heuristics;

using namespace probfd::cli::heuristics;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class ProbabilityAwarePDBHeuristicFactoryFeature
    : public SharedFunctionFeature<
          TaskHeuristicFactory,
          make_shared_from_arg_tuples<
              ProbabilityAwarePDBHeuristicFactory,
              std::shared_ptr<PatternCollectionGenerator>,
              utils::FSeconds,
              downward::cli::utils::LogArgs>> {
public:
    ProbabilityAwarePDBHeuristicFactoryFeature()
        : FunctionFeature(
              "pdbs_heuristic",
              Argument(
                  "patterns",
                  "",
                  "pdbs::classical_generator("
                  "generator=downward::pdbs::systematic(pattern_max_size=2))"),
              Argument("max_time_dominance_pruning", "", "0.0"),
              downward::cli::utils::get_log_arguments())
    {
        document_title("Probability-aware Pattern database heuristic");
        document_synopsis(
            "An admissible heuristic obtained by combining multiple projection "
            "heuristics.");

        document_language_support("action costs", "supported");
        document_language_support("conditional effects", "not supported");
        document_language_support("axioms", "not supported");

        document_property("admissible", "yes");
        document_property("consistent", "yes");
        document_property("safe", "yes");
    }
};
} // namespace

namespace probfd::cli::heuristics {

void add_pdb_heuristic_feature(RawRegistry& raw_registry)
{
    raw_registry
        .insert_feature_plugin<ProbabilityAwarePDBHeuristicFactoryFeature>(
            "probfd",
            "heuristics");
}

} // namespace probfd::cli::heuristics
