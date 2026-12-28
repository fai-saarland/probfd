#ifndef PROBFD_CLI_PDBS_PATTERN_COLLECTION_GENERATOR_H
#define PROBFD_CLI_PDBS_PATTERN_COLLECTION_GENERATOR_H

#include "language/bindings/argument.h"

#include "probfd_cli/pdbs/pattern_collection_generator_options_fwd.h"

namespace probfd::cli::pdbs {

extern language::bindings::ArgumentGroup<
    std::tuple_size_v<PatternCollectionGeneratorArgs>>
get_pattern_collection_generator_arguments();

} // namespace probfd::cli::pdbs

#endif // PROBFD_CLI_PDBS_PATTERN_COLLECTION_GENERATOR_H
