#include "language/parser/lexical_analyzer.h"

#include "language/context.h"
#include "language/token.h"
#include "language/token_stream.h"

#include <algorithm>
#include <array>
#include <optional>
#include <ranges>
#include <sstream>
#include <utility>

using namespace std;

namespace language::parser {

namespace {

/*
  The lexer reads one token at a time with the longest-match rule: at each
  position, the longest possible token is taken, so the result does not depend
  on an order of token rules. Keywords are read as identifiers first and then
  looked up in the keyword table, so identifiers that merely start with a
  keyword (like 'letter' or 'index') stay identifiers.
*/

/*
  Reserved words. 'infinity' is an integer literal; the literal expressions
  convert it to the largest int or to the double infinity.
*/
constexpr array<pair<string_view, TokenType>, 10> keywords{
    {{"let", TokenType::LET},
     {"in", TokenType::IN},
     {"if", TokenType::IF},
     {"then", TokenType::THEN},
     {"else", TokenType::ELSE},
     {"using", TokenType::USING},
     {"namespace", TokenType::NAMESPACE},
     {"true", TokenType::TRUE},
     {"false", TokenType::FALSE},
     {"infinity", TokenType::INTEGER}}};

bool is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' ||
           c == '\r';
}

bool is_digit(char c)
{
    return c >= '0' && c <= '9';
}

bool is_identifier_start(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

bool is_identifier_char(char c)
{
    return is_identifier_start(c) || is_digit(c);
}

bool is_integer_suffix(char c)
{
    return c == 'k' || c == 'K' || c == 'm' || c == 'M' || c == 'g' || c == 'G';
}

/*
  Returns whether the text is a float or an integer, or std::nullopt if it is
  neither.

  A float is a decimal number with a point ('1.5', '.5' or '1.'), an exponent
  with a lowercase 'e' ('1e5') or both ('1.5e-3'). An integer is a sequence of
  digits, optionally followed by one of the suffixes k, m or g (in either
  case).
*/
optional<TokenType> classify_number(string_view number)
{
    size_t index = 0;

    const auto skip_digits = [&]() {
        const size_t begin = index;
        while (index < number.size() && is_digit(number[index])) ++index;
        return index - begin;
    };

    const auto char_is = [&](char c) {
        return index < number.size() && number[index] == c;
    };

    const size_t integer_digits = skip_digits();
    bool is_float = false;

    if (char_is('.')) {
        ++index;
        const size_t fraction_digits = skip_digits();
        if (integer_digits == 0 && fraction_digits == 0) return nullopt;
        is_float = true;
    } else if (integer_digits == 0) {
        return nullopt;
    }

    if (char_is('e')) {
        ++index;
        if (char_is('+') || char_is('-')) ++index;
        if (skip_digits() == 0) return nullopt;
        is_float = true;
    }

    if (!is_float && index < number.size() &&
        is_integer_suffix(number[index])) {
        ++index;
    }

    if (index != number.size()) return nullopt;

    return is_float ? TokenType::FLOAT : TokenType::INTEGER;
}

string
highlight_position(string_view text, const string_view::const_iterator& pos)
{
    ostringstream message_stream;
    for (const auto& [begin, end] : std::views::split(text, '\n')) {
        const bool highlight_in_line = begin <= pos && pos < end;
        message_stream << (highlight_in_line ? "> " : "  ")
                       << string_view{begin, end} << endl;
        if (highlight_in_line) {
            message_stream << string(std::distance(begin, pos) + 2, ' ') << "^"
                           << endl;
        }
    }
    string message = message_stream.str();

    const auto it =
        std::ranges::find_if(message | std::views::reverse, [](int ch) {
            return !isspace(ch);
        });
    message.erase(it.base(), message.end());
    return message;
}

class Lexer {
    string_view text;
    size_t pos = 0;

public:
    explicit Lexer(string_view text)
        : text(text)
    {
    }

    vector<Token> split_tokens(const Context& context)
    {
        vector<Token> tokens;

        for (skip_whitespace(); pos < text.size(); skip_whitespace()) {
            const size_t start = pos;
            const optional<TokenType> type = read_token(context);

            if (!type) {
                context.error(
                    "Unable to recognize next token:\n{}",
                    highlight_position(text, text.begin() + start));
            }

            tokens.emplace_back(string(text.substr(start, pos - start)), *type);
        }

        return tokens;
    }

private:
    bool has_char(size_t index) const
    {
        return index < text.size();
    }

    bool char_is(size_t index, char c) const
    {
        return has_char(index) && text[index] == c;
    }

    void skip_whitespace()
    {
        while (has_char(pos) && is_space(text[pos])) ++pos;
    }

    /*
      Reads the token starting at pos and advances pos behind it. Returns
      std::nullopt if no token starts at pos.
    */
    optional<TokenType> read_token(const Context& context)
    {
        const char c = text[pos];

        switch (c) {
        case '(': ++pos; return TokenType::OPENING_PARENTHESIS;
        case ')': ++pos; return TokenType::CLOSING_PARENTHESIS;
        case '[': ++pos; return TokenType::OPENING_BRACKET;
        case ']': ++pos; return TokenType::CLOSING_BRACKET;
        case ',': ++pos; return TokenType::COMMA;
        case '=': ++pos; return TokenType::EQUALS;
        case '+': ++pos; return TokenType::PLUS;
        case '-': ++pos; return TokenType::MINUS;
        case ':':
            if (char_is(pos + 1, '=')) {
                pos += 2;
                return TokenType::DEFINED_AS;
            }
            if (char_is(pos + 1, ':')) {
                pos += 2;
                return TokenType::SCOPE_RESOLUTION;
            }
            return nullopt;
        case '"': return read_string();
        default: break;
        }

        if (is_digit(c) ||
            (c == '.' && has_char(pos + 1) && is_digit(text[pos + 1]))) {
            return read_number(context);
        }
        if (is_identifier_start(c)) return read_identifier_or_keyword();
        return nullopt;
    }

    /*
      A string is enclosed in quotation marks. Within it, a backslash must be
      followed by a backslash, a quotation mark or 'n'.
    */
    optional<TokenType> read_string()
    {
        size_t index = pos + 1;

        while (has_char(index)) {
            const char c = text[index];

            if (c == '"') {
                pos = index + 1;
                return TokenType::STRING;
            }

            if (c == '\\') {
                if (!has_char(index + 1)) return nullopt;
                const char escaped = text[index + 1];
                if (escaped != '\\' && escaped != '"' && escaped != 'n') {
                    return nullopt;
                }
                index += 2;
            } else {
                ++index;
            }
        }

        return nullopt; // Missing closing quotation mark.
    }

    /*
      Numbers are read like the preprocessing numbers of C: first, the longest
      number-like sequence is read. It starts with a digit or with a point
      followed by a digit and continues with letters, digits, underscores,
      points, and signs directly after an 'e' or 'E'. Then the sequence must be
      a valid integer or float as a whole (see classify_number); otherwise, it
      is an error. For example, '10kb', '123abc', '1.5k' and '1..2' are invalid
      numbers rather than a number followed by other tokens.
    */
    optional<TokenType> read_number(const Context& context)
    {
        const size_t start = pos;
        size_t index = pos + 1;

        while (has_char(index)) {
            const char c = text[index];
            if ((c == 'e' || c == 'E') &&
                (char_is(index + 1, '+') || char_is(index + 1, '-'))) {
                index += 2;
            } else if (is_identifier_char(c) || c == '.') {
                ++index;
            } else {
                break;
            }
        }

        const string_view number = text.substr(start, index - start);
        const optional<TokenType> type = classify_number(number);

        if (!type) {
            context.error(
                "Invalid number '{}':\n{}",
                number,
                highlight_position(text, text.begin() + start));
        }

        pos = index;
        return type;
    }

    optional<TokenType> read_identifier_or_keyword()
    {
        const size_t start = pos;
        while (has_char(pos) && is_identifier_char(text[pos])) ++pos;

        const string_view word = text.substr(start, pos - start);
        const auto keyword =
            ranges::find(keywords, word, &pair<string_view, TokenType>::first);
        return keyword != keywords.end() ? keyword->second
                                         : TokenType::IDENTIFIER;
    }
};

} // namespace

TokenStream split_tokens(std::string_view text)
{
    Context context;
    TraceBlock block(context, "Splitting Tokens.");
    return TokenStream(Lexer(text).split_tokens(context));
}

} // namespace language::parser
