#ifndef TRANSLATE_SYSTEM_EXIT_H
#define TRANSLATE_SYSTEM_EXIT_H

#include <stdexcept>

namespace translate {

/*
  Ends the translator with exit code 1 and the message, as raise SystemExit
  and failed assertions on the input do in the Python translator.
*/
class SystemExit : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/*
  Ends the translator with exit code 22 and the message, as
  sys.exit(TRANSLATE_ERROR) does in the Python translator.
*/
class TranslateError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

} // namespace translate

#endif
