#include "translate/pddl_parser/lisp_parser.h"

#include "translate/pddl_parser/parse_error.h"

#include "translate/join.h"
#include "translate/python_repr.h"

#include <cstddef>
#include <format>
#include <utility>

namespace translate::pddl_parser {

namespace {

std::string to_python_repr(const LispItem& item)
{
    if (item.is_word()) {
        return python_repr(item.get_word());
    }
    return std::format("[{}]", join(item.get_list(), ", ", to_python_repr));
}

// Splits the text into lines as Python's universal newlines mode does.
std::vector<std::string> split_lines(std::string_view text)
{
    std::vector<std::string> lines;
    std::string line;
    for (std::size_t i = 0; i != text.size(); ++i) {
        const char c = text[i];
        if (c == '\n' || c == '\r') {
            if (c == '\r' && i + 1 != text.size() && text[i + 1] == '\n') {
                ++i;
            }
            line += '\n';
            lines.push_back(std::move(line));
            line.clear();
        } else {
            line += c;
        }
    }
    if (!line.empty()) {
        lines.push_back(std::move(line));
    }
    return lines;
}

std::string latin1_to_utf8(std::string_view text)
{
    std::string result;
    for (const char c : text) {
        const auto code = static_cast<unsigned char>(c);
        if (code < 0x80) {
            result += c;
        } else {
            result += static_cast<char>(0xc0 | (code >> 6));
            result += static_cast<char>(0x80 | (code & 0x3f));
        }
    }
    return result;
}

// The ASCII characters that str.split() treats as whitespace in Python.
bool is_whitespace(char c)
{
    return c == ' ' || (c >= '\t' && c <= '\r') || (c >= '\x1c' && c <= '\x1f');
}

char to_lower(char c)
{
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}

std::vector<std::string> tokenize(std::string_view contents)
{
    std::vector<std::string> tokens;
    for (const std::string& full_line : split_lines(contents)) {
        // Strip comments.
        const std::string_view line =
            std::string_view(full_line).substr(0, full_line.find(';'));

        for (const char c : line) {
            if (static_cast<unsigned char>(c) >= 0x80) {
                throw ParseError(
                    std::format(
                        "Non-ASCII character outside comment: {}",
                        latin1_to_utf8(line.substr(
                            0,
                            line.empty() ? 0 : line.size() - 1))));
            }
        }

        std::string token;
        const auto end_token = [&] {
            if (!token.empty()) {
                tokens.push_back(std::move(token));
                token.clear();
            }
        };
        for (const char c : line) {
            if (c == '(' || c == ')') {
                end_token();
                tokens.emplace_back(1, c);
            } else if (c == '?') {
                end_token();
                token += c;
            } else if (is_whitespace(c)) {
                end_token();
            } else {
                token += to_lower(c);
            }
        }
        end_token();
    }
    return tokens;
}

class TokenStream {
    std::vector<std::string> tokens;
    std::size_t position = 0;

public:
    explicit TokenStream(std::vector<std::string> tokens)
        : tokens(std::move(tokens))
    {
    }

    bool has_next() const
    {
        return position != tokens.size();
    }

    std::string next()
    {
        return std::move(tokens[position++]);
    }
};

// Parses the rest of a block whose leading '(' has been read.
LispList parse_list_aux(TokenStream& tokens)
{
    LispList result;
    for (;;) {
        if (!tokens.has_next()) {
            throw ParseError("Missing ')'");
        }
        std::string token = tokens.next();
        if (token == ")") {
            return result;
        }
        if (token == "(") {
            result.push_back({parse_list_aux(tokens)});
        } else {
            result.push_back({std::move(token)});
        }
    }
}

} // namespace

bool LispItem::is_word() const
{
    return std::holds_alternative<std::string>(value);
}

bool LispItem::is_word(std::string_view word) const
{
    return is_word() && get_word() == word;
}

bool LispItem::is_list() const
{
    return std::holds_alternative<LispList>(value);
}

const std::string& LispItem::get_word() const
{
    return std::get<std::string>(value);
}

const LispList& LispItem::get_list() const
{
    return std::get<LispList>(value);
}

std::string to_python_str(const LispItem& item)
{
    return item.is_word() ? item.get_word() : to_python_repr(item);
}

LispList parse_nested_list(std::string_view contents)
{
    TokenStream tokens(tokenize(contents));
    if (!tokens.has_next()) {
        // The Python translator fails here.
        throw ParseError("Expected '(', got end of file.");
    }
    const std::string first_token = tokens.next();
    if (first_token != "(") {
        throw ParseError(std::format("Expected '(', got {}.", first_token));
    }
    LispList result = parse_list_aux(tokens);
    if (tokens.has_next()) {
        throw ParseError(std::format("Unexpected token: {}.", tokens.next()));
    }
    return result;
}

} // namespace translate::pddl_parser
