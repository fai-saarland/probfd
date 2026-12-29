#include "downward_cli/evaluators/combining_evaluator_options.h"

#include "language/bindings/argument.h"

#include "downward_cli/evaluators/evaluator_options.h"

#include "downward/utils/log_proxy.h"

#include "downward/evaluator.h"

using namespace std;

using namespace language::bindings;

namespace downward::cli::combining_evaluator {

ArgumentGroup<std::tuple_size_v<CombiningEvaluatorArgs>>
get_combining_evaluator_arguments(const string& description)
{
    return join_arguments(
        Argument("evals", "at least one evaluator"),
        get_evaluator_arguments(description));
}

} // namespace downward::cli::combining_evaluator
