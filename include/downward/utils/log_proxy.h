#ifndef UTILS_LOG_PROXY_H
#define UTILS_LOG_PROXY_H

#include <format>
#include <memory>
#include <ostream>
#include <print>
#include <string_view>
#include <utility>

namespace downward::utils {
/*
  Simple line-based logger that prepends time and peak memory info to each line
  of output. Lines should be eventually terminated by endl. Logs are written to
  stdout.

  Internal class encapsulated by LogProxy, defined in log_proxy.cc.
*/
class Log;

enum class Verbosity;
} // namespace downward::utils

namespace downward::utils {

template <typename T>
concept StreamInsertable = requires(T t, std::ostream& out) { out << t; };

/*
  This class wraps Log which holds onto the used stream (currently hard-coded
  to be cout) and any further options for modifying output (currently only
  the verbosity level).

  The wrapped class Log is a line-based logger that prepends time and peak
  memory info to each line of output. Lines should be eventually terminated by
  endl. Logs are written to stdout.

  We need to have this wrapper because we want to be able to return plain
  objects (as opposed to pointers) in function get_log_for_verbosity,
  which internally returns a wrapper to the default Log if default options
  are specified or a new instance if non-default options are specified.
*/
class LogProxy {
    std::shared_ptr<Log> log;

public:
    operator std::ostream&() const;

    LogProxy& operator<<(const StreamInsertable auto& elem)
    {
        get_stream() << elem;
        return *this;
    }

    using manip_function = std::ostream& (*)(std::ostream&);

    LogProxy& operator<<(manip_function f);

    template <typename... Args>
    void print(std::format_string<Args...> text, Args&&... args)
    {
        std::print(get_stream(), text, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void println(std::format_string<Args...> text, Args&&... args)
    {
        std::println(get_stream(), text, std::forward<Args>(args)...);
    }

    void println();

    void print(std::string_view s);

    void println(std::string_view s);

    bool is_at_least_normal() const;

    bool is_at_least_verbose() const;

    bool is_at_least_debug() const;

    // TODO: implement an option for logging warnings.
    bool is_warning() const;

private:
    explicit LogProxy(std::shared_ptr<Log> log);

    std::ostream& get_stream() const;
    Verbosity get_verbosity() const;

    friend LogProxy get_log_for_verbosity(Verbosity verbosity);
    friend LogProxy get_silent_log();
};

} // namespace downward::utils

#endif
