#ifndef LANGUAGE_QUALIFIED_NAMES_H
#define LANGUAGE_QUALIFIED_NAMES_H

#include <string>
#include <string_view>
#include <vector>

/*
  Unlike keywords.h, this header does not include the token types, so it can
  be included together with the Windows headers, whose macros IN, TRUE and
  FALSE clash with them.
*/

namespace language {

// The spelling of the scope resolution operator, as in a::b.
inline constexpr std::string_view SCOPE_RESOLUTION_OPERATOR = "::";

// The qualified name with the given components as written in an expression,
// e.g. a::b for {"a", "b"}. It is meant for messages, documentation and
// default values.
inline std::string format_qualified_name(const std::vector<std::string>& path)
{
    std::string result;
    for (const std::string& component : path) {
        if (!result.empty()) {
            result.append(SCOPE_RESOLUTION_OPERATOR);
        }
        result.append(component);
    }
    return result;
}

} // namespace language

#endif
