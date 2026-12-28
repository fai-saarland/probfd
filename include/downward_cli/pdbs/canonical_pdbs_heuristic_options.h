#ifndef DOWNWARD_PLUGINS_PDBS_CANONICAL_PDBS_HEURISTIC_H
#define DOWNWARD_PLUGINS_PDBS_CANONICAL_PDBS_HEURISTIC_H

#include "language/bindings/argument.h"

#include "downward/utils/timer.h"

#include <tuple>

namespace downward::cli::pdbs {

using CanonicalPDBsArgs = std::tuple<utils::FSeconds>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<CanonicalPDBsArgs>>
get_canonical_pdbs_arguments();

} // namespace downward::cli::pdbs

#endif
