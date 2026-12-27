#ifndef PROBFD_CLI_PDBS_PATTERN_GENERATOR_H
#define PROBFD_CLI_PDBS_PATTERN_GENERATOR_H

#include "language/bindings/argument.h"

#include "probfd_cli/pdbs/pattern_generator_options_fwd.h"

namespace probfd::cli::pdbs {

extern language::bindings::ArgumentGroup<
    std::tuple_size_v<PatternGeneratorArgs>>
get_pattern_generator_arguments();

} // namespace probfd::cli::pdbs

#endif // PROBFD_CLI_PDBS_PATTERN_GENERATOR_H
