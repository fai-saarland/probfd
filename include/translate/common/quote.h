#ifndef TRANSLATE_COMMON_QUOTE_H
#define TRANSLATE_COMMON_QUOTE_H

#include <string>
#include <string_view>

namespace translate::common {

// The text in single quotes, as messages of the translator show names.
std::string quote(std::string_view text);

} // namespace translate::common

#endif
