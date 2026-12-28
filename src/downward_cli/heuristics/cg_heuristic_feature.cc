#include "downward_cli/heuristics/cg_heuristic_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/heuristics/heuristic_options.h"

#include "downward/heuristics/cg_heuristic.h"

#include "downward/utils/logging.h"
#include "downward/utils/validation.h"

#include "downward/task_dependent_factory.h"
#include "downward/task_transformation.h"

using namespace std;
using namespace downward;
using namespace downward::cg_heuristic;
using namespace downward::utils;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::get_heuristic_arguments;
using downward::cli::HeuristicArgs;

namespace {
class CGHeuristicFactory : public TaskDependentFactory<Evaluator> {
    std::shared_ptr<TaskTransformation> transformation;
    bool cache_estimates;
    std::string description;
    utils::Verbosity verbosity;
    int max_cache_size;

public:
    CGHeuristicFactory(
        int max_cache_size,
        shared_ptr<TaskTransformation> transformation,
        bool cache_estimates,
        string description,
        utils::Verbosity verbosity)
        : transformation(std::move(transformation))
        , cache_estimates(cache_estimates)
        , description(std::move(description))
        , verbosity(verbosity)
        , max_cache_size(max_cache_size)
    {
        utils::validate_param_non_negative("max_cache_size", max_cache_size);
    }

    unique_ptr<Evaluator> create_object(const SharedAbstractTask& task) override
    {
        auto transformation_result = transformation->transform(task);
        return std::make_unique<CGHeuristic>(
            description,
            verbosity,
            task,
            std::move(transformation_result),
            cache_estimates,
            max_cache_size);
    }
};

class CGHeuristicFeature
    : public SharedFunctionFeature<
          TaskDependentFactory<Evaluator>,
          construct_shared<
              CGHeuristicFactory,
              int,
              std::shared_ptr<downward::TaskTransformation>,
              bool,
              std::string,
              downward::utils::Verbosity>> {
public:
    CGHeuristicFeature()
        : FunctionFeature(
              "cg_heuristic",
              Argument(
                  "max_cache_size",
                  "maximum number of cached entries per variable (set to 0 to "
                  "disable cache)",
                  "1000000"),
              get_heuristic_arguments("cg"))
    {
        document_title("Causal graph heuristic");

        document_language_support("action costs", "supported");
        document_language_support("conditional effects", "supported");
        document_language_support(
            "axioms",
            "supported (in the sense that the planner won't complain -- "
            "handling of axioms might be very stupid "
            "and even render the heuristic unsafe)");

        document_property("admissible", "no");
        document_property("consistent", "no");
        document_property("safe", "no");
        document_property("preferred operators", "yes");
    }
};
} // namespace

namespace downward::cli::heuristics {

void add_cg_heuristic_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<CGHeuristicFeature>(
        "downward",
        "heuristics");
}

} // namespace downward::cli::heuristics
