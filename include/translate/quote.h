#ifndef TRANSLATE_QUOTE_H
#define TRANSLATE_QUOTE_H

#include <string>
#include <string_view>

namespace translate {

// The text in single quotes, as messages of the translator show names.
std::string quote(std::string_view text);

} // namespace translate

#endif
