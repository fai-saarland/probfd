#ifndef DOWNWARD_PLUGINS_PRUNING_METHOD_H
#define DOWNWARD_PLUGINS_PRUNING_METHOD_H

#include "language/bindings/argument.h"

#include <tuple>
#include <vector>

namespace downward::utils {
enum class Verbosity;
}

namespace language::bindings {
class Feature;
} // namespace language::bindings

namespace downward::cli {

extern void document_pruning_notes(language::bindings::Feature& feature);

using PruningArgs = std::tuple<utils::Verbosity>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<PruningArgs>>
get_pruning_arguments();

} // namespace downward::cli

#endif
