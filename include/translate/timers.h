#ifndef TRANSLATE_TIMERS_H
#define TRANSLATE_TIMERS_H

#include <chrono>
#include <string>

namespace translate {

// Measures the CPU time of the process and the wall-clock time, as Timer in
// timers.py.
class Timer {
    double start_clock;
    std::chrono::steady_clock::time_point start_time;

public:
    Timer();

    // The CPU time since the start in seconds, as time.process_time().
    double get_cpu_time() const;

    // Formats the times as '[0.123s CPU, 0.456s wall-clock]'.
    std::string to_string() const;
};

/*
  Prints 'text...' and, when it is destroyed, the time it existed, as timing
  in timers.py. With block, the text is on its own line and the time on a
  line 'text: time'; otherwise both are on one line. If an exception ends
  the timing, it prints nothing.
*/
class [[nodiscard]] Timing {
    std::string text;
    bool block;
    int uncaught_exceptions;
    Timer timer;

public:
    explicit Timing(std::string text, bool block = false);

    Timing(const Timing&) = delete;

    Timing& operator=(const Timing&) = delete;

    ~Timing();
};

} // namespace translate

#endif
