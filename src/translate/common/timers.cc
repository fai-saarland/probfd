#include "translate/common/timers.h"

#include <cstdio>
#include <exception>
#include <format>
#include <print>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/times.h>
#include <unistd.h>
#endif

namespace translate::common {

namespace {

// The user and system time of the process in seconds, as os.times() gives.
double get_process_cpu_time()
{
#ifdef _WIN32
    FILETIME creation_time;
    FILETIME exit_time;
    FILETIME kernel_time;
    FILETIME user_time;
    GetProcessTimes(
        GetCurrentProcess(),
        &creation_time,
        &exit_time,
        &kernel_time,
        &user_time);
    const auto to_seconds = [](const FILETIME& time) {
        const auto ticks =
            (static_cast<unsigned long long>(time.dwHighDateTime) << 32) |
            time.dwLowDateTime;
        // FILETIME counts in units of 100 nanoseconds.
        return static_cast<double>(ticks) / 1e7;
    };
    return to_seconds(user_time) + to_seconds(kernel_time);
#else
    tms times_info;
    times(&times_info);
    const auto ticks_per_second = static_cast<double>(sysconf(_SC_CLK_TCK));
    return static_cast<double>(times_info.tms_utime + times_info.tms_stime) /
           ticks_per_second;
#endif
}

} // namespace

Timer::Timer()
    : start_clock(get_process_cpu_time())
    , start_time(std::chrono::steady_clock::now())
{
}

double Timer::get_cpu_time() const
{
    return get_process_cpu_time() - start_clock;
}

std::string Timer::to_string() const
{
    const std::chrono::duration<double> wall_time =
        std::chrono::steady_clock::now() - start_time;
    return std::format(
        "[{:.3f}s CPU, {:.3f}s wall-clock]",
        get_process_cpu_time() - start_clock,
        wall_time.count());
}

Timing::Timing(std::string text, bool block)
    : text(std::move(text))
    , block(block)
    , uncaught_exceptions(std::uncaught_exceptions())
{
    if (block) {
        std::println("{}...", this->text);
    } else {
        std::print("{}... ", this->text);
    }
    std::fflush(stdout);
}

Timing::~Timing()
{
    if (std::uncaught_exceptions() > uncaught_exceptions) {
        return;
    }
    if (block) {
        std::println("{}: {}", text, timer.to_string());
    } else {
        std::println("{}", timer.to_string());
    }
    std::fflush(stdout);
}

} // namespace translate::common
