#include "downward/utils/logging.h"

#include <iostream>
#include <memory>

using namespace std;

namespace downward::utils {

Log::Log(Verbosity verbosity)
    : stream(std::cout)
    , verbosity(verbosity)
{
}

/*
  NOTE: When adding more options to Log, make sure to adapt the if block in
  get_log_for_verbosity below to test for *all* default values used for
  global_log here.
*/

static shared_ptr<Log> global_log = make_shared<Log>(Verbosity::NORMAL);

LogProxy get_log_for_verbosity(const Verbosity& verbosity)
{
    if (verbosity == Verbosity::NORMAL) {
        return LogProxy(global_log);
    }
    return LogProxy(make_shared<Log>(verbosity));
}

LogProxy get_silent_log()
{
    return utils::get_log_for_verbosity(utils::Verbosity::SILENT);
}

} // namespace downward::utils
