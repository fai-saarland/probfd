#ifndef DOWNWARD_PLUGINS_HEURISTIC_H
#define DOWNWARD_PLUGINS_HEURISTIC_H

#include "language/bindings/argument.h"

#include <memory>
#include <string>
#include <tuple>

namespace downward {
class TaskTransformation;
}

namespace downward::utils {
enum class Verbosity;
}

namespace downward::cli {

using HeuristicArgs = std::tuple<
    std::shared_ptr<TaskTransformation>,
    bool,
    std::string,
    utils::Verbosity>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<HeuristicArgs>>
get_heuristic_arguments(const std::string& description);

} // namespace downward::cli

#endif
