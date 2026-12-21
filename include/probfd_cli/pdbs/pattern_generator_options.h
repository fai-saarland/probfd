#ifndef PROBFD_CLI_PDBS_PATTERN_GENERATOR_H
#define PROBFD_CLI_PDBS_PATTERN_GENERATOR_H

#include "probfd_cli/pdbs/pattern_generator_options_fwd.h"

namespace language::plugins {
class Feature;
} // namespace language::plugins

namespace probfd::cli::pdbs {

extern void
add_pattern_generator_options_to_feature(language::plugins::Feature& feature);

} // namespace probfd::cli::pdbs

#endif // PROBFD_CLI_PDBS_PATTERN_GENERATOR_H
