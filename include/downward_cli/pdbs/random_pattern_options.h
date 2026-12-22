#ifndef DOWNWARD_PLUGINS_PDBS_RANDOM_PATTERN_H
#define DOWNWARD_PLUGINS_PDBS_RANDOM_PATTERN_H

#include "language/plugins/argument.h"

#include <tuple>

namespace language::plugins {
class Feature;
} // namespace language::plugins

namespace downward::cli::pdbs {

extern void document_random_pattern_implementation_notes(
    language::plugins::Feature& feature);

using RandomPatternBidirectionalArgs = std::tuple<bool>;

extern language::plugins::ArgumentGroup<
    std::tuple_size_v<RandomPatternBidirectionalArgs>>
get_random_pattern_bidirectional_argument();

} // namespace downward::cli::pdbs

#endif
