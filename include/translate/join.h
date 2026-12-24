#ifndef TRANSLATE_JOIN_H
#define TRANSLATE_JOIN_H

#include <functional>
#include <string>
#include <string_view>

namespace translate {

/*
  Joins the texts of the elements with the separator in between, as
  separator.join(map(to_text, range)) does in Python.
*/
template <typename Range, typename ToText>
std::string join(const Range& range, std::string_view separator, ToText to_text)
{
    std::string result;
    bool first = true;
    for (const auto& element : range) {
        if (!first) {
            result += separator;
        }
        first = false;
        result += std::invoke(to_text, element);
    }
    return result;
}

// Joins strings with the separator in between.
template <typename Range>
std::string join(const Range& range, std::string_view separator)
{
    return join(range, separator, [](const auto& text) -> decltype(auto) {
        return text;
    });
}

} // namespace translate

#endif
