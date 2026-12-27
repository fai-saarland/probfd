#ifndef LANGUAGE_TOKEN_H
#define LANGUAGE_TOKEN_H

#include <string>

namespace language {

enum class TokenType {
    OPENING_PARENTHESIS,
    CLOSING_PARENTHESIS,
    OPENING_BRACKET,
    CLOSING_BRACKET,
    COMMA,
    EQUALS,
    SCOPE_RESOLUTION,
    PLUS,
    MINUS,
    STAR,
    SLASH,
    PERCENT,
    ARROW,
    LESS,
    GREATER,
    LET,
    DEFINED_AS,
    COLON,
    IN,
    IF,
    THEN,
    ELSE,
    USING,
    NAMESPACE,
    ENUM,
    FUNCTIONAL,
    CONVERT,
    TRUE,
    FALSE,
    STRING,
    INTEGER,
    FLOAT,
    LITERAL_SUFFIX,
    IDENTIFIER
};

struct Token {
    std::string content;
    TokenType type;
};

extern std::string_view token_type_name(TokenType token_type);

extern std::ostream& operator<<(std::ostream& out, TokenType token_type);
extern std::ostream& operator<<(std::ostream& out, const Token& token);
} // namespace language

#include <format>
#include <vector>

template <>
struct std::hash<language::TokenType> {
    size_t operator()(const language::TokenType& t) const noexcept
    {
        return static_cast<size_t>(t);
    }
};

template <>
struct std::formatter<language::TokenType> {
    static constexpr auto parse(const std::format_parse_context& ctx)
    {
        return ctx.begin();
    }

    static auto
    format(const language::TokenType& token_type, std::format_context& ctx)
    {
        return std::format_to(ctx.out(), "{}", token_type_name(token_type));
    }
};

template <>
struct std::formatter<language::Token> {
    static constexpr auto parse(const std::format_parse_context& ctx)
    {
        return ctx.begin();
    }

    static auto format(const language::Token& token, std::format_context& ctx)
    {
        return std::format_to(
            ctx.out(),
            "<Type: '{}', Value: '{}'>",
            token.type,
            token.content);
    }
};

#endif
