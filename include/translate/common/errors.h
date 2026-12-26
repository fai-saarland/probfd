#ifndef TRANSLATE_COMMON_ERRORS_H
#define TRANSLATE_COMMON_ERRORS_H

#include <stdexcept>

namespace translate::common {

/*
  Invalid input, such as an unreadable file or an inconsistent task. The
  translator ends with exit code 1.
*/
class InputError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Input that uses a feature which the translator does not support.
class UnsupportedError : public InputError {
public:
    using InputError::InputError;
};

/*
  Options that do not fit the task, such as a budget below an operator cost
  that is not an integer. The translator ends with exit code 22.
*/
class IncompatibleOptionsError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/*
  Options that cannot be read, such as a malformed number. The translator
  ends with exit code 31.
*/
class UsageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

} // namespace translate::common

#endif
