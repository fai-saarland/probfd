#include "downward_cli/evaluators/pref_evaluator_feature.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/evaluators/evaluator_options.h"

#include "downward/evaluators/pref_evaluator.h"

#include "downward/utils/logging.h"

#include "downward/task_dependent_factory.h"

using namespace std;
using namespace downward;
using namespace downward::pref_evaluator;
using namespace downward::utils;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::EvaluatorArgs;
using downward::cli::get_evaluator_arguments;

namespace {

class PrefEvaluatorFactory : public TaskDependentFactory<Evaluator> {
    std::string description;
    Verbosity verbosity;

public:
    PrefEvaluatorFactory(std::string description, Verbosity verbosity)
        : description(std::move(description))
        , verbosity(verbosity)
    {
    }

    unique_ptr<Evaluator> create_object(const SharedAbstractTask&) override
    {
        return std::make_unique<PrefEvaluator>(description, verbosity);
    }
};

class PrefEvaluatorFeature
    : public SharedFunctionFeature<
          TaskDependentFactory<Evaluator>,
          construct_shared<
              PrefEvaluatorFactory,
              std::string,
              downward::utils::Verbosity>> {
public:
    PrefEvaluatorFeature()
        : FunctionFeature("pref", get_evaluator_arguments("pref"))
    {
        document_subcategory("evaluators_basic");
        document_title("Preference evaluator");
        document_synopsis("Returns 0 if preferred is true and 1 otherwise.");
    }
};

} // namespace

namespace downward::cli::evaluators {

void add_pref_evaluator_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<PrefEvaluatorFeature>(
        "downward",
        "evaluators");
}

} // namespace downward::cli::evaluators
