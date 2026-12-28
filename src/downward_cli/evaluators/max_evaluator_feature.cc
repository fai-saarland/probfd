#include "downward_cli/evaluators/max_evaluator_feature.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/evaluators/combining_evaluator_options.h"

#include "downward/evaluators/max_evaluator.h"

#include "downward/utils/logging.h"

#include "downward/task_dependent_factory.h"
#include "downward/utils/validation.h"

using namespace std;

using namespace downward;
using namespace downward::utils;
using namespace downward::max_evaluator;

using namespace downward::cli;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::combining_evaluator::get_combining_evaluator_arguments;

using downward::cli::combining_evaluator::CombiningEvaluatorArgs;

namespace {

class MaxEvaluatorFactory : public TaskDependentFactory<Evaluator> {
    std::string description;
    Verbosity verbosity;
    vector<shared_ptr<TaskDependentFactory<Evaluator>>> evaluator_factories;

public:
    MaxEvaluatorFactory(
        vector<shared_ptr<TaskDependentFactory<Evaluator>>> evaluator_factories,
        std::string description,
        Verbosity verbosity)
        : description(std::move(description))
        , verbosity(verbosity)
        , evaluator_factories(std::move(evaluator_factories))
    {
        downward::utils::validate_param_non_empty(
            "evals",
            this->evaluator_factories);
    }

    unique_ptr<Evaluator> create_object(const SharedAbstractTask& task) override
    {
        std::vector<std::shared_ptr<Evaluator>> evaluators;

        for (const auto& factory : evaluator_factories) {
            evaluators.push_back(factory->create_object(task));
        }

        return std::make_unique<MaxEvaluator>(
            description,
            verbosity,
            std::move(evaluators));
    }
};

class MaxEvaluatorFeature
    : public SharedFunctionFeature<
          TaskDependentFactory<Evaluator>,
          construct_shared<
              MaxEvaluatorFactory,
              std::vector<std::shared_ptr<
                  downward::TaskDependentFactory<downward::Evaluator>>>,
              std::string,
              downward::utils::Verbosity>> {
public:
    MaxEvaluatorFeature()
        : FunctionFeature("max", get_combining_evaluator_arguments("max"))
    {
        document_subcategory("evaluators_basic");
        document_title("Max evaluator");
        document_synopsis("Calculates the maximum of the sub-evaluators.");
    }
};

} // namespace

namespace downward::cli::evaluators {

void add_max_evaluator_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<MaxEvaluatorFeature>(
        "downward",
        "evaluators");
}

} // namespace downward::cli::evaluators
