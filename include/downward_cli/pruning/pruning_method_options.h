#ifndef DOWNWARD_PLUGINS_PRUNING_METHOD_H
#define DOWNWARD_PLUGINS_PRUNING_METHOD_H

#include <tuple>
#include <vector>

namespace downward::utils {
enum class Verbosity;
}

namespace language::plugins {
class Feature;
} // namespace language::plugins

namespace downward::cli {

extern void add_pruning_options_to_feature(language::plugins::Feature& feature);

using PruningArgs = std::tuple<utils::Verbosity>;

} // namespace downward::cli

#endif
