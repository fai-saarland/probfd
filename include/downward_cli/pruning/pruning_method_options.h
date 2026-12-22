#ifndef DOWNWARD_PLUGINS_PRUNING_METHOD_H
#define DOWNWARD_PLUGINS_PRUNING_METHOD_H

#include "language/plugins/argument.h"

#include <tuple>
#include <vector>

namespace downward::utils {
enum class Verbosity;
}

namespace language::plugins {
class Feature;
} // namespace language::plugins

namespace downward::cli {

extern void document_pruning_notes(language::plugins::Feature& feature);

using PruningArgs = std::tuple<utils::Verbosity>;

extern language::plugins::ArgumentGroup<std::tuple_size_v<PruningArgs>>
get_pruning_arguments();

} // namespace downward::cli

#endif
