#include "downward_cli/evaluators/evaluator_options.h"

#include "downward_cli/utils/logging_options.h"

#include "language/plugins/plugin.h"

#include "downward/utils/logging.h"

using namespace std;

using namespace language;
using namespace language::plugins;

namespace downward::cli {

void add_evaluator_options_to_feature(
    Feature& feature,
    const string& description)
{
    feature.add_option<string>(
        "description",
        "description used to identify evaluator in logs",
        "\"" + description + "\"");
    utils::add_log_options_to_feature(feature);
}

} // namespace downward::cli