#ifndef PROBFD_CLI_PDBS_PATTERN_COLLECTION_GENERATOR_MULTIPLE_H
#define PROBFD_CLI_PDBS_PATTERN_COLLECTION_GENERATOR_MULTIPLE_H

#include "language/bindings/argument.h"

#include "probfd_cli/pdbs/pattern_collection_generator_multiple_options_fwd.h"

#include <memory>
#include <utility>

// Forward Declarations
namespace probfd::cli::pdbs {

extern language::bindings::ArgumentGroup<
    std::tuple_size_v<PatternCollectionGeneratorMultipleArgs>>
get_multiple_arguments();

} // namespace probfd::cli::pdbs

#endif // PROBFD_CLI_PDBS_PATTERN_COLLECTION_GENERATOR_MULTIPLE_H
