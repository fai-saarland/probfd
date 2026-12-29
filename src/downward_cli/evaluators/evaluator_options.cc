#include "downward_cli/evaluators/evaluator_options.h"

#include "downward_cli/utils/logging_options.h"

#include "language/bindings/argument.h"

#include "downward/utils/log_proxy.h"

using namespace std;

using namespace language;
using namespace language::bindings;

namespace downward::cli {

ArgumentGroup<std::tuple_size_v<EvaluatorArgs>>
get_evaluator_arguments(const string& description)
{
    return join_arguments(
        Argument(
            "description",
            "description used to identify evaluator in logs",
            format("\"{}\"", description)),
        utils::get_log_arguments());
}

} // namespace downward::cli