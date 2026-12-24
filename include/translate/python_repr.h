#ifndef TRANSLATE_PYTHON_REPR_H
#define TRANSLATE_PYTHON_REPR_H

#include <string>
#include <string_view>

namespace translate {

/*
  Formats an ASCII string as repr() does in Python, e.g. 'a' or "it's", so
  that messages show strings as the Python translator does.
*/
std::string python_repr(std::string_view text);

} // namespace translate

#endif
