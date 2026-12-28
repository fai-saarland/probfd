#include "downward_cli/heuristics/cea_heuristic_feature.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/heuristics/heuristic_options.h"

#include "downward/heuristics/cea_heuristic.h"

#include "downward/utils/logging.h"

#include "downward/task_dependent_factory.h"
#include "downward/task_transformation.h"

using namespace std;
using namespace downward;
using namespace downward::cea_heuristic;
using namespace downward::utils;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::get_heuristic_arguments;
using downward::cli::HeuristicArgs;

namespace {
class ContextEnhancedAdditiveHeuristicFactory
    : public TaskDependentFactory<Evaluator> {
    std::shared_ptr<TaskTransformation> transformation;
    bool cache_estimates;
    std::string description;
    utils::Verbosity verbosity;

public:
    ContextEnhancedAdditiveHeuristicFactory(
        shared_ptr<TaskTransformation> transformation,
        bool cache_estimates,
        string description,
        utils::Verbosity verbosity)
        : transformation(std::move(transformation))
        , cache_estimates(cache_estimates)
        , description(std::move(description))
        , verbosity(verbosity)
    {
    }

    unique_ptr<Evaluator> create_object(const SharedAbstractTask& task) override
    {
        auto transformation_result = transformation->transform(task);
        return std::make_unique<ContextEnhancedAdditiveHeuristic>(
            description,
            verbosity,
            task,
            std::move(transformation_result),
            cache_estimates);
    }
};

class ContextEnhancedAdditiveHeuristicFeature
    : public SharedFunctionFeature<
          TaskDependentFactory<Evaluator>,
          construct_shared<
              ContextEnhancedAdditiveHeuristicFactory,
              std::shared_ptr<downward::TaskTransformation>,
              bool,
              std::string,
              downward::utils::Verbosity>> {
public:
    ContextEnhancedAdditiveHeuristicFeature()
        : FunctionFeature("cea_heuristic", get_heuristic_arguments("cea"))
    {
        document_title("Context-enhanced additive heuristic");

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

void add_cea_heuristic_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<ContextEnhancedAdditiveHeuristicFeature>(
        "downward",
        "heuristics");
}

} // namespace downward::cli::heuristics
