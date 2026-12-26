#ifndef TRANSLATE_COMMON_SYSTEM_EXIT_H
#define TRANSLATE_COMMON_SYSTEM_EXIT_H

#include <stdexcept>

namespace translate::common {

/*
  Ends the translator with exit code 1 and the message, for invalid or
  unsupported input.
*/
class SystemExit : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/*
  Ends the translator with exit code 22 and the message, for options that
  do not fit the task.
*/
class TranslateError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

} // namespace translate::common

#endif
