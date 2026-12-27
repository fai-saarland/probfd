#ifndef LANGUAGE_KEYWORDS_H
#define LANGUAGE_KEYWORDS_H

#include "language/qualified_names.h"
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
inline constexpr std::array<std::pair<std::string_view, TokenType>, 13>
    keywords{{{"let", TokenType::LET},
              {"in", TokenType::IN},
              {"if", TokenType::IF},
              {"then", TokenType::THEN},
              {"else", TokenType::ELSE},
              {"using", TokenType::USING},
              {"namespace", TokenType::NAMESPACE},
              {"enum", TokenType::ENUM},
              {"fun", TokenType::FUNCTIONAL},
              {"convert", TokenType::CONVERT},
              {"true", TokenType::TRUE},
              {"false", TokenType::FALSE},
              {"infinity", TokenType::INTEGER}}};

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
