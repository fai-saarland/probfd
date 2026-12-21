#ifndef DOWNWARD_PLUGINS_PDBS_PATTERN_COLLECTION_GENERATOR_MULTIPLE_H
#define DOWNWARD_PLUGINS_PDBS_PATTERN_COLLECTION_GENERATOR_MULTIPLE_H

#include "downward/utils/timer.h"

#include <tuple>

namespace downward::utils {
enum class Verbosity;
class RandomNumberGenerator;
}

namespace language::plugins {
class Feature;
class Options;
} // namespace language::plugins

namespace downward::cli::pdbs {

extern void add_multiple_algorithm_implementation_notes_to_feature(
    language::plugins::Feature& feature);

extern void
add_multiple_options_to_feature(language::plugins::Feature& feature);

using PatternCollectionGeneratorMultipleArgs = std::tuple<
    utils::Verbosity,
    int,
    int,
    utils::FSeconds,
    utils::FSeconds,
    utils::FSeconds,
    double,
    bool,
    std::shared_ptr<downward::utils::RandomNumberGenerator>>;

extern PatternCollectionGeneratorMultipleArgs
get_multiple_arguments_from_options(const language::plugins::Options& opts);

} // namespace downward::cli::pdbs

#endif
