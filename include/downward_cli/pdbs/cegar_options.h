#ifndef DOWNWARD_PLUGINS_PDBS_CEGAR_H
#define DOWNWARD_PLUGINS_PDBS_CEGAR_H

#include "language/plugins/argument.h"

#include <tuple>

namespace language::plugins {
class Feature;
} // namespace language::plugins

namespace downward::cli::pdbs {

extern void
document_cegar_implementation_notes(language::plugins::Feature& feature);

using CEGARWildcardArgs = std::tuple<bool>;

extern language::plugins::ArgumentGroup<std::tuple_size_v<CEGARWildcardArgs>>
get_cegar_wildcard_argument();

} // namespace downward::cli::pdbs

#endif
