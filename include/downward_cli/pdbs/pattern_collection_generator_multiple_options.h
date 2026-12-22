#ifndef DOWNWARD_PLUGINS_PDBS_PATTERN_COLLECTION_GENERATOR_MULTIPLE_H
#define DOWNWARD_PLUGINS_PDBS_PATTERN_COLLECTION_GENERATOR_MULTIPLE_H

#include "language/plugins/argument.h"

#include "downward/utils/timer.h"

#include <tuple>

namespace downward::utils {
enum class Verbosity;
class RandomNumberGenerator;
}

namespace language::plugins {
class Feature;
} // namespace language::plugins

namespace downward::cli::pdbs {

extern void document_multiple_algorithm_implementation_notes(
    language::plugins::Feature& feature);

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

extern language::plugins::ArgumentGroup<
    std::tuple_size_v<PatternCollectionGeneratorMultipleArgs>>
get_multiple_arguments();

} // namespace downward::cli::pdbs

#endif
