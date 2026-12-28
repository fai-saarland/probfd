#include "downward_cli/pdbs/pattern_generator_options.h"

#include "downward_cli/utils/logging_options.h"

#include "language/bindings/argument.h"

using namespace std;

using namespace language;
using namespace language::bindings;

namespace downward::cli::pdbs {

ArgumentGroup<std::tuple_size_v<GeneratorArgs>> get_generator_arguments()
{
    return join_arguments(utils::get_log_arguments());
}

} // namespace downward::cli::pdbs
