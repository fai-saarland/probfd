#include "translate/python_repr.h"

#include <format>

namespace translate {

std::string python_repr(std::string_view text)
{
    const char quote = text.contains('\'') && !text.contains('"') ? '"' : '\'';

    std::string result(1, quote);
    for (const char c : text) {
        if (c == quote || c == '\\') {
            result += '\\';
            result += c;
        } else if (c == '\t') {
            result += "\\t";
        } else if (c == '\n') {
            result += "\\n";
        } else if (c == '\r') {
            result += "\\r";
        } else if (static_cast<unsigned char>(c) < 0x20 || c == 0x7f) {
            result += std::format("\\x{:02x}", static_cast<unsigned char>(c));
        } else {
            result += c;
        }
    }
    result += quote;
    return result;
}

} // namespace translate
