#include "downward_cli/evaluators/weighted_evaluator_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/evaluators/evaluator_options.h"

#include "downward/evaluators/weighted_evaluator.h"

#include "downward/utils/logging.h"

#include "downward/task_dependent_factory.h"

using namespace std;
using namespace downward;
using namespace downward::utils;
using namespace downward::weighted_evaluator;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::EvaluatorArgs;
using downward::cli::get_evaluator_arguments;

namespace {

class WeightedEvaluatorFactory : public TaskDependentFactory<Evaluator> {
    std::string description;
    Verbosity verbosity;
    std::shared_ptr<TaskDependentFactory<Evaluator>> eval_factory;
    int weight;

public:
    WeightedEvaluatorFactory(
        std::shared_ptr<TaskDependentFactory<Evaluator>> eval_factory,
        int weight,
        std::string description,
        Verbosity verbosity)
        : description(std::move(description))
        , verbosity(verbosity)
        , eval_factory(std::move(eval_factory))
        , weight(weight)
    {
    }

    unique_ptr<Evaluator> create_object(const SharedAbstractTask& task) override
    {
        auto eval = eval_factory->create_object(task);
        return std::make_unique<WeightedEvaluator>(
            description,
            verbosity,
            std::move(eval),
            weight);
    }
};

class WeightedEvaluatorFeature
    : public SharedFunctionFeature<
          TaskDependentFactory<Evaluator>,
          construct_shared<
              WeightedEvaluatorFactory,
              shared_ptr<TaskDependentFactory<Evaluator>>,
              int,
              std::string,
              downward::utils::Verbosity>> {
public:
    WeightedEvaluatorFeature()
        : FunctionFeature(
              "weight",
              Argument("eval", "evaluator"),
              Argument("weight", "weight"),
              get_evaluator_arguments("weight"))
    {
        document_subcategory("evaluators_basic");
        document_title("Weighted evaluator");
        document_synopsis(
            "Multiplies the value of the evaluator with the given weight.");
    }
};

} // namespace

namespace downward::cli::evaluators {

void add_weighted_evaluator_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<WeightedEvaluatorFeature>(
        "downward",
        "evaluators");
}

} // namespace downward::cli::evaluators
