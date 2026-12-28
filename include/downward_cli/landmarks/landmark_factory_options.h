#ifndef DOWNWARD_PLUGINS_LANDMARKS_LANDMARK_FACTORY_H
#define DOWNWARD_PLUGINS_LANDMARKS_LANDMARK_FACTORY_H

#include "language/bindings/argument.h"

#include <tuple>

namespace downward::utils {
enum class Verbosity;
}

namespace downward::cli::landmarks {

using LandmarkFactoryArgs = std::tuple<utils::Verbosity>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<LandmarkFactoryArgs>>
get_landmark_factory_arguments();

extern language::bindings::Argument get_use_orders_argument();

} // namespace downward::cli::landmarks

#endif
