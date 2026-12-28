#include "downward_cli/heuristics/canonical_pdbs_heuristic_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/heuristics/heuristic_options.h"

#include "downward_cli/pdbs/canonical_pdbs_heuristic_options.h"

#include "downward/pdbs/canonical_pdbs_heuristic.h"

#include "downward/task_dependent_factory.h"
#include "downward/task_transformation.h"

using namespace std;
using namespace downward;
using namespace downward::utils;
using namespace downward::pdbs;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::get_heuristic_arguments;
using downward::cli::HeuristicArgs;

using downward::cli::pdbs::CanonicalPDBsArgs;
using downward::cli::pdbs::get_canonical_pdbs_arguments;

namespace {
class CanonicalPDBsHeuristicFactory : public TaskDependentFactory<Evaluator> {
    std::shared_ptr<TaskTransformation> transformation;
    bool cache_estimates;
    std::string description;
    utils::Verbosity verbosity;
    std::shared_ptr<PatternCollectionGenerator> generator;
    FSeconds max_time_dominance_pruning;

public:
    CanonicalPDBsHeuristicFactory(
        std::shared_ptr<PatternCollectionGenerator> generator,
        FSeconds max_time_dominance_pruning,
        shared_ptr<TaskTransformation> transformation,
        bool cache_estimates,
        string description,
        utils::Verbosity verbosity)
        : transformation(std::move(transformation))
        , cache_estimates(cache_estimates)
        , description(std::move(description))
        , verbosity(verbosity)
        , generator(std::move(generator))
        , max_time_dominance_pruning(max_time_dominance_pruning)
    {
    }

    unique_ptr<Evaluator> create_object(const SharedAbstractTask& task) override
    {
        auto transformation_result = transformation->transform(task);

        return std::make_unique<CanonicalPDBsHeuristic>(
            description,
            verbosity,
            task,
            std::move(transformation_result),
            cache_estimates,
            std::move(generator),
            max_time_dominance_pruning);
    }
};

class CanonicalPDBsHeuristicFeature
    : public SharedFunctionFeature<
          TaskDependentFactory<Evaluator>,
          construct_shared<
              CanonicalPDBsHeuristicFactory,
              shared_ptr<PatternCollectionGenerator>,
              downward::utils::FSeconds,
              std::shared_ptr<downward::TaskTransformation>,
              bool,
              std::string,
              downward::utils::Verbosity>> {
public:
    CanonicalPDBsHeuristicFeature()
        : FunctionFeature(
              "cpdbs_heuristic",
              Argument(
                  "patterns",
                  "pattern generation method",
                  "pdbs::systematic(pattern_max_size=1)"),
              get_canonical_pdbs_arguments(),
              get_heuristic_arguments("cpdbs"))
    {
        document_subcategory("heuristics_pdb");
        document_title("Canonical PDB");
        document_synopsis(
            "The canonical pattern database heuristic is calculated as "
            "follows. "
            "For a given pattern collection C, the value of the "
            "canonical heuristic function is the maximum over all "
            "maximal additive subsets A in C, where the value for one subset "
            "S in A is the sum of the heuristic values for all patterns in S "
            "for a given state.");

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

namespace downward::cli::heuristics {

void add_canonical_pdbs_heuristic_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<CanonicalPDBsHeuristicFeature>(
        "downward",
        "heuristics");
}

} // namespace downward::cli::heuristics
