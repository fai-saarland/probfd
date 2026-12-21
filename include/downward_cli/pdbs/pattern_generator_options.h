#ifndef DOWNWARD_PLUGINS_PDBS_PATTERN_GENERATOR_H
#define DOWNWARD_PLUGINS_PDBS_PATTERN_GENERATOR_H

#include <tuple>

namespace downward::utils {
enum class Verbosity;
}

namespace language::plugins {
class Feature;
class Options;
} // namespace language::plugins

namespace downward::cli::pdbs {

extern void
add_generator_options_to_feature(language::plugins::Feature& feature);

using GeneratorArgs = std::tuple<downward::utils::Verbosity>;

extern GeneratorArgs
get_generator_arguments_from_options(const language::plugins::Options& opts);

} // namespace downward::cli::pdbs

#endif
