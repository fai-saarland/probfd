#include "downward_cli/utils/logging_options.h"

#include "language/bindings/argument.h"

#include "downward/utils/verbosity.h"

using namespace std;

using namespace language;
using namespace language::bindings;

using downward::utils::Verbosity;

namespace downward::cli::utils {

ArgumentGroup<tuple_size_v<LogArgs>> get_log_arguments()
{
    return join_arguments(Argument(
        "verbosity",
        "Option to specify the verbosity level.",
        "downward::utils::Verbosity::normal"));
}

} // namespace downward::cli::utils
