#ifndef DOWNWARD_PLUGINS_PDBS_PATTERN_COLLECTION_GENERATOR_MULTIPLE_H
#define DOWNWARD_PLUGINS_PDBS_PATTERN_COLLECTION_GENERATOR_MULTIPLE_H

#include "language/bindings/argument.h"

#include "downward/utils/timer.h"

#include <tuple>

namespace downward::utils {
enum class Verbosity;
class RandomNumberGenerator;
} // namespace downward::utils

namespace language::bindings {
class Feature;
} // namespace language::bindings

namespace downward::cli::pdbs {

extern void document_multiple_algorithm_implementation_notes(
    language::bindings::Feature& feature);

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

extern language::bindings::ArgumentGroup<
    std::tuple_size_v<PatternCollectionGeneratorMultipleArgs>>
get_multiple_arguments();

} // namespace downward::cli::pdbs

#endif
