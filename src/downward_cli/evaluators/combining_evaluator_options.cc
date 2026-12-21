#include "downward_cli/evaluators/combining_evaluator_options.h"

#include "language/plugins/plugin.h"

#include "downward_cli/evaluators/evaluator_options.h"

#include "downward/utils/logging.h"

#include "downward/evaluator.h"

using namespace std;

using namespace language::plugins;

namespace downward::cli::combining_evaluator {

void add_combining_evaluator_options_to_feature(
    Feature& feature,
    const string& description)
{
    feature.add_list_option<shared_ptr<TaskDependentFactory<Evaluator>>>(
        "evals",
        "at least one evaluator");
    add_evaluator_options_to_feature(feature, description);
}

} // namespace downward::cli::combining_evaluator
