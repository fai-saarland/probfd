#ifndef UTILS_LOGGING_COMPONENT_H
#define UTILS_LOGGING_COMPONENT_H

#include "downward/utils/log_proxy.h"

namespace downward::utils {
enum class Verbosity;
}

namespace downward::utils {

class LoggingComponent {
protected:
    mutable LogProxy log_;

    explicit LoggingComponent(Verbosity verbosity);

    explicit LoggingComponent(LogProxy log);
};

} // namespace downward::utils

#endif
