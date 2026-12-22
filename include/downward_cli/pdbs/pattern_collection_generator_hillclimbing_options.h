#ifndef DOWNWARD_PLUGINS_PDBS_PATTERN_COLLECTION_GENERATOR_HILLCLIMBING_H
#define DOWNWARD_PLUGINS_PDBS_PATTERN_COLLECTION_GENERATOR_HILLCLIMBING_H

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

extern void document_hillclimbing_notes(language::plugins::Feature& feature);

using HillclimbingArgs = std::tuple<
    int,
    int,
    int,
    int,
    utils::FSeconds,
    std::shared_ptr<downward::utils::RandomNumberGenerator>>;

extern language::plugins::ArgumentGroup<std::tuple_size_v<HillclimbingArgs>>
get_hillclimbing_arguments();

} // namespace downward::cli::pdbs

#endif
