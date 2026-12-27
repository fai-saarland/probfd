#ifndef DOWNWARD_PLUGINS_UTILS_LOGGING_H
#define DOWNWARD_PLUGINS_UTILS_LOGGING_H

#include "language/bindings/argument.h"

#include <tuple>

namespace downward::utils {
enum class Verbosity;
}

namespace downward::cli::utils {

using LogArgs = std::tuple<downward::utils::Verbosity>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<LogArgs>>
get_log_arguments();

} // namespace downward::cli::utils

#endif
