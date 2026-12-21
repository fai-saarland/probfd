#ifndef PROBFD_CLI_PDBS_CEGAR_OPTIONS_H
#define PROBFD_CLI_PDBS_CEGAR_OPTIONS_H

#include "cegar_options_fwd.h"

// Forward Declarations
namespace language::plugins {
class Feature;
} // namespace language::plugins

namespace probfd::cli::pdbs {

extern void
add_cegar_wildcard_option_to_feature(language::plugins::Feature& feature);

} // namespace probfd::cli::pdbs

#endif // PROBFD_CLI_PDBS_CEGAR_OPTIONS_H
