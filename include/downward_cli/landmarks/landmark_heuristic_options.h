#ifndef DOWNWARD_PLUGINS_LANDMARKS_LANDMARK_HEURISTIC_H
#define DOWNWARD_PLUGINS_LANDMARKS_LANDMARK_HEURISTIC_H

#include "language/plugins/argument.h"

#include <memory>
#include <string>
#include <tuple>

namespace downward {
class TaskTransformation;
} // namespace downward

namespace downward::utils {
enum class Verbosity;
}

namespace language::plugins {
class Feature;
} // namespace language::plugins

namespace downward::landmarks {
class LandmarkFactory;
}

namespace downward::cli::landmarks {

extern void
document_landmark_heuristic_notes(language::plugins::Feature& feature);

using LandmarkHeuristicArgs = std::tuple<
    std::shared_ptr<downward::landmarks::LandmarkFactory>,
    bool,
    bool,
    bool,
    bool,
    std::shared_ptr<TaskTransformation>,
    bool,
    std::string,
    utils::Verbosity>;

extern language::plugins::ArgumentGroup<
    std::tuple_size_v<LandmarkHeuristicArgs>>
get_landmark_heuristic_arguments(const std::string& description);

} // namespace downward::cli::landmarks

#endif
