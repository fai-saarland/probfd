#ifndef DOWNWARD_PLUGINS_PDBS_RANDOM_PATTERN_H
#define DOWNWARD_PLUGINS_PDBS_RANDOM_PATTERN_H

#include "language/bindings/argument.h"

#include <tuple>

namespace language::bindings {
class Feature;
} // namespace language::bindings

namespace downward::cli::pdbs {

extern void document_random_pattern_implementation_notes(
    language::bindings::Feature& feature);

using RandomPatternBidirectionalArgs = std::tuple<bool>;

extern language::bindings::ArgumentGroup<
    std::tuple_size_v<RandomPatternBidirectionalArgs>>
get_random_pattern_bidirectional_argument();

} // namespace downward::cli::pdbs

#endif
