#include "probfd_cli/pdbs/pattern_collection_generator_options.h"

#include "language/bindings/argument.h"

#include "downward_cli/utils/logging_options.h"

using namespace language;
using namespace language::bindings;

using downward::cli::utils::get_log_arguments;

namespace probfd::cli::pdbs {

ArgumentGroup<std::tuple_size_v<PatternCollectionGeneratorArgs>>
get_pattern_collection_generator_arguments()
{
    return join_arguments(get_log_arguments());
}

} // namespace probfd::cli::pdbs
