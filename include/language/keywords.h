#ifndef LANGUAGE_KEYWORDS_H
#define LANGUAGE_KEYWORDS_H

#include "language/token.h"

#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace language {

/*
  Reserved words. 'infinity' is an integer literal; the literal expressions
  convert it to the largest int or to the double infinity.
*/
inline constexpr std::array<std::pair<std::string_view, TokenType>, 11>
    keywords{{{"let", TokenType::LET},
              {"in", TokenType::IN},
              {"if", TokenType::IF},
              {"then", TokenType::THEN},
              {"else", TokenType::ELSE},
              {"using", TokenType::USING},
              {"namespace", TokenType::NAMESPACE},
              {"enum", TokenType::ENUM},
              {"true", TokenType::TRUE},
              {"false", TokenType::FALSE},
              {"infinity", TokenType::INTEGER}}};

// The spelling of the scope resolution operator, as in a::b.
inline constexpr std::string_view SCOPE_RESOLUTION_OPERATOR = "::";

// The qualified name with the given components as written in an expression,
// e.g. a::b for {"a", "b"}. It is meant for messages and documentation.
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

constexpr bool is_identifier_start(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

constexpr bool is_identifier_char(char c)
{
    return is_identifier_start(c) || (c >= '0' && c <= '9');
}

constexpr bool is_keyword(std::string_view word)
{
    return std::ranges::contains(
        keywords,
        word,
        &std::pair<std::string_view, TokenType>::first);
}

// Whether the word is read as an identifier token, so not as a keyword.
constexpr bool is_identifier(std::string_view word)
{
    return !word.empty() && is_identifier_start(word.front()) &&
           std::ranges::all_of(word, is_identifier_char) && !is_keyword(word);
}

} // namespace language

#endif
