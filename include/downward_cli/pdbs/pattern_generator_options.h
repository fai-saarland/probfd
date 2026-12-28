#ifndef DOWNWARD_PLUGINS_PDBS_PATTERN_GENERATOR_H
#define DOWNWARD_PLUGINS_PDBS_PATTERN_GENERATOR_H

#include "language/bindings/argument.h"

#include <tuple>

namespace downward::utils {
enum class Verbosity;
}

namespace downward::cli::pdbs {

using GeneratorArgs = std::tuple<downward::utils::Verbosity>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<GeneratorArgs>>
get_generator_arguments();

} // namespace downward::cli::pdbs

#endif
