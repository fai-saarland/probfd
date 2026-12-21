#ifndef DOWNWARD_PLUGINS_UTILS_LOGGING_H
#define DOWNWARD_PLUGINS_UTILS_LOGGING_H

#include <tuple>

namespace downward::utils {
enum class Verbosity;
}

namespace language::plugins {
class Feature;
class Options;
} // namespace language::plugins

namespace downward::cli::utils {

extern void add_log_options_to_feature(language::plugins::Feature& feature);

using LogArgs = std::tuple<downward::utils::Verbosity>;

extern LogArgs
get_log_arguments_from_options(const language::plugins::Options& opts);

} // namespace downward::cli::utils

#endif
