#ifndef UTILS_VERBOSITY_H
#define UTILS_VERBOSITY_H

namespace downward::utils {
class LogProxy;
}

namespace downward::utils {
// See get_log_arguments for documentation.
enum class Verbosity { SILENT, NORMAL, VERBOSE, DEBUG };

extern LogProxy get_log_for_verbosity(Verbosity verbosity);
extern LogProxy get_silent_log();
} // namespace downward::utils

#endif
