#ifndef DOWNWARD_PLUGINS_UTILS_LOGGING_H
#define DOWNWARD_PLUGINS_UTILS_LOGGING_H

#include <tuple>

namespace downward::utils {
enum class Verbosity;
}

namespace language::plugins {
class Feature;
} // namespace language::plugins

namespace downward::cli::utils {

extern void add_log_options_to_feature(language::plugins::Feature& feature);

using LogArgs = std::tuple<downward::utils::Verbosity>;

} // namespace downward::cli::utils

#endif
