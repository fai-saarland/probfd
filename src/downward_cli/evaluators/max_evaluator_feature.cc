#include "downward_cli/evaluators/max_evaluator_feature.h"

#include "language/plugins/plugin.h"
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
using namespace language::plugins;

using downward::cli::combining_evaluator ::
    add_combining_evaluator_options_to_feature;

using downward::cli::combining_evaluator ::
    get_combining_evaluator_arguments_from_options;

namespace {

class MaxEvaluatorFactory : public TaskDependentFactory<Evaluator> {
    std::string description;
    Verbosity verbosity;
    vector<shared_ptr<TaskDependentFactory<Evaluator>>> evaluator_factories;

public:
    MaxEvaluatorFactory(
        std::string description,
        Verbosity verbosity,
        vector<shared_ptr<TaskDependentFactory<Evaluator>>> evaluator_factories)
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
            std::move(evaluators),
            description,
            verbosity);
    }
};

class MaxEvaluatorFeature
    : public SharedTypedFeature<TaskDependentFactory<Evaluator>> {
public:
    MaxEvaluatorFeature()
        : TypedFeature("max")
    {
        document_subcategory("evaluators_basic");
        document_title("Max evaluator");
        document_synopsis("Calculates the maximum of the sub-evaluators.");
        add_combining_evaluator_options_to_feature(*this, "max");
    }

    shared_ptr<TaskDependentFactory<Evaluator>>
    create_component(const Options& opts, const Context& context) const override
    {
        return make_shared_from_arg_tuples<MaxEvaluatorFactory>(
            get_combining_evaluator_arguments_from_options(context, opts));
    }
};

} // namespace

namespace downward::cli::evaluators {

void add_max_evaluator_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<MaxEvaluatorFeature>();
}

} // namespace downward::cli::evaluators
