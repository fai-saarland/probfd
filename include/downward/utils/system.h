#ifndef UTILS_SYSTEM_H
#define UTILS_SYSTEM_H

#define LINUX 0
#define OSX 1
#define WINDOWS 2

#if defined(_WIN32)
#define OPERATING_SYSTEM WINDOWS
#elif defined(__APPLE__)
#define OPERATING_SYSTEM OSX
#else
#define OPERATING_SYSTEM LINUX
#endif

#include "downward/utils/byte_units.h"

namespace downward::utils {
enum class ExitCode;
}

namespace downward::utils {
[[noreturn]]
extern void exit_with_reentrant(ExitCode returncode);

Kibibytes get_peak_memory_in_kib();
const char* get_exit_code_message_reentrant(ExitCode exitcode);
bool is_exit_code_error_reentrant(ExitCode exitcode);
void register_event_handlers();
void report_exit_code_reentrant(ExitCode exitcode);
int get_process_id();
} // namespace downward::utils

#endif
