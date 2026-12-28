#include "downward_cli/evaluators/g_evaluator_feature.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/evaluators/evaluator_options.h"

#include "downward/evaluators/g_evaluator.h"

#include "downward/utils/logging.h"

#include "downward/task_dependent_factory.h"

using namespace std;

using namespace downward;
using namespace downward::utils;
using namespace downward::g_evaluator;

using namespace downward::cli;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {

class GEvaluatorFactory : public TaskDependentFactory<Evaluator> {
    std::string description;
    Verbosity verbosity;

public:
    GEvaluatorFactory(std::string description, Verbosity verbosity)
        : description(std::move(description))
        , verbosity(verbosity)
    {
    }

    unique_ptr<Evaluator> create_object(const SharedAbstractTask&) override
    {
        return std::make_unique<GEvaluator>(description, verbosity);
    }
};

class GEvaluatorFeature
    : public SharedFunctionFeature<
          TaskDependentFactory<Evaluator>,
          construct_shared<
              GEvaluatorFactory,
              std::string,
              downward::utils::Verbosity>> {
public:
    GEvaluatorFeature()
        : FunctionFeature("g", get_evaluator_arguments("g"))
    {
        document_subcategory("evaluators_basic");
        document_title("g-value evaluator");
        document_synopsis(
            "Returns the g-value (path cost) of the search node.");
    }
};

} // namespace

namespace downward::cli::evaluators {

void add_g_evaluator_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<GEvaluatorFeature>(
        "downward",
        "evaluators");
}

} // namespace downward::cli::evaluators
