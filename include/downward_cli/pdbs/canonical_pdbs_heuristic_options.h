#ifndef DOWNWARD_PLUGINS_PDBS_CANONICAL_PDBS_HEURISTIC_H
#define DOWNWARD_PLUGINS_PDBS_CANONICAL_PDBS_HEURISTIC_H

#include "downward/utils/timer.h"

#include <tuple>

namespace language::plugins {
class Feature;
class Options;
} // namespace language::plugins

namespace downward::cli::pdbs {

void add_canonical_pdbs_options_to_feature(language::plugins::Feature& feature);

using CanonicalPDBsArgs = std::tuple<utils::FSeconds>;

extern CanonicalPDBsArgs get_canonical_pdbs_arguments_from_options(
    const language::plugins::Options& opts);

} // namespace downward::cli::pdbs

#endif
