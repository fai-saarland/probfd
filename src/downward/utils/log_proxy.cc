#include "downward/utils/log_proxy.h"
#include "downward/utils/verbosity.h"

#include <iostream>
#include <memory>
#include <utility>

using namespace std;

namespace downward::utils {

class Log {
    std::ostream& stream;
    const Verbosity verbosity;

public:
    explicit Log(Verbosity verbosity)
        : stream(std::cout)
        , verbosity(verbosity)
    {
    }

    std::ostream& get_stream() const
    {
        return stream;
    }

    Verbosity get_verbosity() const
    {
        return verbosity;
    }
};

LogProxy::LogProxy(std::shared_ptr<Log> log)
    : log(std::move(log))
{
}

std::ostream& LogProxy::get_stream() const
{
    return log->get_stream();
}

Verbosity LogProxy::get_verbosity() const
{
    return log->get_verbosity();
}

LogProxy::operator std::ostream&() const
{
    return get_stream();
}

LogProxy& LogProxy::operator<<(manip_function f)
{
    get_stream() << f;
    return *this;
}

void LogProxy::println()
{
    std::println(get_stream());
}

void LogProxy::print(std::string_view s)
{
    get_stream() << s;
}

void LogProxy::println(std::string_view s)
{
    get_stream() << s << "\n";
}

bool LogProxy::is_at_least_normal() const
{
    return get_verbosity() >= Verbosity::NORMAL;
}

bool LogProxy::is_at_least_verbose() const
{
    return get_verbosity() >= Verbosity::VERBOSE;
}

bool LogProxy::is_at_least_debug() const
{
    return get_verbosity() >= Verbosity::DEBUG;
}

bool LogProxy::is_warning() const
{
    return get_verbosity() != Verbosity::SILENT;
}

/*
  NOTE: When adding more options to Log, make sure to adapt the if block in
  get_log_for_verbosity below to test for *all* default values used for
  global_log here.
*/

static shared_ptr<Log> global_log = make_shared<Log>(Verbosity::NORMAL);

LogProxy get_log_for_verbosity(Verbosity verbosity)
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
