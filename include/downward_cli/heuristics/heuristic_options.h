#ifndef DOWNWARD_PLUGINS_HEURISTIC_H
#define DOWNWARD_PLUGINS_HEURISTIC_H

#include <memory>
#include <string>
#include <tuple>

namespace downward {
class TaskTransformation;
}

namespace downward::utils {
enum class Verbosity;
}

namespace language::plugins {
class Feature;
} // namespace language::plugins

namespace downward::cli {

extern void add_heuristic_options_to_feature(
    language::plugins::Feature& feature,
    const std::string& description);

using HeuristicArgs = std::tuple<
    std::shared_ptr<TaskTransformation>,
    bool,
    std::string,
    utils::Verbosity>;

} // namespace downward::cli

#endif
