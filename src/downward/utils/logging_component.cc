#include "downward/utils/logging_component.h"

#include "downward/utils/verbosity.h"

#include <utility>

namespace downward::utils {

LoggingComponent::LoggingComponent(Verbosity verbosity)
    : log_(get_log_for_verbosity(verbosity))
{
}

LoggingComponent::LoggingComponent(LogProxy log)
    : log_(std::move(log))
{
}

} // namespace downward::utils
