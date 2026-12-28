#include "downward_cli/evaluators/const_evaluator_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/evaluators/evaluator_options.h"

#include "downward/evaluators/const_evaluator.h"

#include "downward/utils/logging.h"
#include "downward/utils/validation.h"

#include "downward/task_dependent_factory.h"

using namespace std;
using namespace downward;
using namespace downward::utils;
using namespace downward::const_evaluator;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::EvaluatorArgs;
using downward::cli::get_evaluator_arguments;

namespace {
class ConstEvaluatorFactory : public TaskDependentFactory<Evaluator> {
    std::string description;
    Verbosity verbosity;
    int value;

public:
    ConstEvaluatorFactory(
        int value,
        std::string description,
        Verbosity verbosity)
        : description(std::move(description))
        , verbosity(verbosity)
        , value(value)
    {
        utils::validate_param_non_negative("value", value);
    }

    unique_ptr<Evaluator> create_object(const SharedAbstractTask&) override
    {
        return std::make_unique<ConstEvaluator>(description, verbosity, value);
    }
};

class ConstEvaluatorFeature
    : public SharedFunctionFeature<
          TaskDependentFactory<Evaluator>,
          construct_shared<
              ConstEvaluatorFactory,
              int,
              std::string,
              downward::utils::Verbosity>> {
public:
    ConstEvaluatorFeature()
        : FunctionFeature(
              "const",
              Argument("value", "the constant value", "1"),
              get_evaluator_arguments("const"))
    {
        document_subcategory("evaluators_basic");
        document_title("Constant evaluator");
        document_synopsis("Returns a constant value.");
    }
};
} // namespace

namespace downward::cli::evaluators {

void add_const_evaluator_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<ConstEvaluatorFeature>(
        "downward",
        "evaluators");
}

} // namespace downward::cli::evaluators
