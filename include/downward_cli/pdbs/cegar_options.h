#ifndef DOWNWARD_PLUGINS_PDBS_CEGAR_H
#define DOWNWARD_PLUGINS_PDBS_CEGAR_H

#include "language/bindings/argument.h"

#include <tuple>

namespace language::bindings {
class Feature;
} // namespace language::bindings

namespace downward::cli::pdbs {

extern void
document_cegar_implementation_notes(language::bindings::Feature& feature);

using CEGARWildcardArgs = std::tuple<bool>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<CEGARWildcardArgs>>
get_cegar_wildcard_argument();

} // namespace downward::cli::pdbs

#endif
