#ifndef DOWNWARD_PLUGINS_SEARCH_ALGORITHM_H
#define DOWNWARD_PLUGINS_SEARCH_ALGORITHM_H

#include "downward/utils/timer.h"

#include <memory>
#include <string>
#include <tuple>

namespace downward {
enum OperatorCost : unsigned short;
class PruningMethod;
} // namespace downward

namespace downward::utils {
enum class Verbosity;
}

namespace language::plugins {
class Feature;
} // namespace language::plugins

namespace downward::utils {
class RandomNumberGenerator;
}

namespace downward::cli {

extern void
add_search_pruning_options_to_feature(language::plugins::Feature& feature);

using SearchPruningArgs = std::tuple<std::shared_ptr<PruningMethod>>;

extern void add_search_algorithm_options_to_feature(
    language::plugins::Feature& feature,
    const std::string& description);

using SearchAlgorithmArgs = std::tuple<
    OperatorCost,
    int,
    downward::utils::FSeconds,
    std::string,
    utils::Verbosity>;

extern void
add_successors_order_options_to_feature(language::plugins::Feature& feature);

using SuccessorsOrderArgs = std::
    tuple<bool, bool, std::shared_ptr<downward::utils::RandomNumberGenerator>>;

} // namespace downward::cli

#endif
