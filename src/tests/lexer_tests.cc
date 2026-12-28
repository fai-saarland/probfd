#include <gtest/gtest.h>

#include "language/parser/lexical_analyzer.h"

#include "language/context.h"
#include "language/token.h"
#include "language/token_stream.h"

#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace language;

using enum language::TokenType;

namespace {

/*
  A token as a pair of its type and its text, so that GoogleTest can compare
  and print lists of tokens.
*/
using LexedToken = std::pair<TokenType, std::string>;

using Tokens = std::vector<LexedToken>;

/*
  Splits the text into tokens. Fails the current test if the lexer reports an
  error.
*/
Tokens lex(std::string_view text)
{
    Tokens result;

    try {
        const TokenStream tokens = parser::split_tokens(text);
        const Context context;
        for (int i = 0; i != tokens.size(); ++i) {
            const Token token = tokens.peek(context, i);
            result.emplace_back(token.type, token.content);
        }
    } catch (const ContextError& error) {
        ADD_FAILURE() << "Unexpected lexer error for '" << text << "':\n"
                      << error.what();
    }

    return result;
}

/*
  Returns the message of the error the lexer reports for the text, or
  std::nullopt if the text is split into tokens without an error.
*/
std::optional<std::string> lex_error(std::string_view text)
{
    try {
        parser::split_tokens(text);
    } catch (const ContextError& error) {
        return error.what();
    }

    return std::nullopt;
}

/*
  The part of a lexer error message that shows where the error is: the lines
  after the line that describes the error.
*/
std::string highlight_of(const std::string& message)
{
    const auto description = message.find("\n\n");
    const auto highlight = description == std::string::npos
                               ? std::string::npos
                               : message.find('\n', description + 2);
    if (highlight == std::string::npos) {
        return std::format("<no highlight in: {}>", message);
    }
    return message.substr(highlight + 1);
}

// Whether the lexer error message for the text contains the description.
bool has_error_description(std::string_view text, std::string_view description)
{
    const auto error = lex_error(text);
    return error && error->find(description) != std::string::npos;
}

} // namespace

// Token categories

TEST(LexerTests, test_punctuation)
{
    EXPECT_EQ(
        lex("( ) [ ] , = + - := : ->"),
        (Tokens{{OPENING_PARENTHESIS, "("},
                {CLOSING_PARENTHESIS, ")"},
                {OPENING_BRACKET, "["},
                {CLOSING_BRACKET, "]"},
                {COMMA, ","},
                {EQUALS, "="},
                {PLUS, "+"},
                {MINUS, "-"},
                {DEFINED_AS, ":="},
                {COLON, ":"},
                {ARROW, "->"}}));
}

TEST(LexerTests, test_keywords)
{
    EXPECT_EQ(
        lex("let in true false fun convert"),
        (Tokens{{LET, "let"},
                {IN, "in"},
                {TRUE, "true"},
                {FALSE, "false"},
                {FUNCTIONAL, "fun"},
                {CONVERT, "convert"}}));
}

TEST(LexerTests, test_angle_brackets)
{
    // '>' is read on its own, except in '->'.
    EXPECT_EQ(
        lex("<a>->"),
        (Tokens{{LESS, "<"},
                {IDENTIFIER, "a"},
                {GREATER, ">"},
                {ARROW, "->"}}));
}

TEST(LexerTests, test_colons)
{
    // The longest token is read: '::' and ':=' before ':'.
    EXPECT_EQ(
        lex("x : 1"),
        (Tokens{{IDENTIFIER, "x"}, {COLON, ":"}, {INTEGER, "1"}}));
    EXPECT_EQ(lex(": ="), (Tokens{{COLON, ":"}, {EQUALS, "="}}));
    EXPECT_EQ(
        lex(":::="),
        (Tokens{{SCOPE_RESOLUTION, "::"}, {DEFINED_AS, ":="}}));
    EXPECT_EQ(
        lex("a:b::c"),
        (Tokens{{IDENTIFIER, "a"},
                {COLON, ":"},
                {IDENTIFIER, "b"},
                {SCOPE_RESOLUTION, "::"},
                {IDENTIFIER, "c"}}));
}

TEST(LexerTests, test_arrows)
{
    EXPECT_EQ(
        lex("x->y"),
        (Tokens{{IDENTIFIER, "x"}, {ARROW, "->"}, {IDENTIFIER, "y"}}));
    EXPECT_EQ(lex("-->"), (Tokens{{MINUS, "-"}, {ARROW, "->"}}));
    EXPECT_EQ(
        lex("->-1"),
        (Tokens{{ARROW, "->"}, {MINUS, "-"}, {INTEGER, "1"}}));
    // An arrow is not split by whitespace.
    EXPECT_EQ(lex("- >"), (Tokens{{MINUS, "-"}, {GREATER, ">"}}));
}

TEST(LexerTests, test_lambda)
{
    EXPECT_EQ(
        lex("fun(x : int) -> int: x"),
        (Tokens{{FUNCTIONAL, "fun"},
                {OPENING_PARENTHESIS, "("},
                {IDENTIFIER, "x"},
                {COLON, ":"},
                {IDENTIFIER, "int"},
                {CLOSING_PARENTHESIS, ")"},
                {ARROW, "->"},
                {IDENTIFIER, "int"},
                {COLON, ":"},
                {IDENTIFIER, "x"}}));
}

TEST(LexerTests, test_identifiers_starting_with_fun)
{
    EXPECT_EQ(
        lex("funny fun_ fun1 Fun"),
        (Tokens{{IDENTIFIER, "funny"},
                {IDENTIFIER, "fun_"},
                {IDENTIFIER, "fun1"},
                {IDENTIFIER, "Fun"}}));
}

TEST(LexerTests, test_infinity_is_an_integer)
{
    EXPECT_EQ(lex("infinity"), (Tokens{{INTEGER, "infinity"}}));
}

TEST(LexerTests, test_identifiers)
{
    EXPECT_EQ(
        lex("x X _ _x x1 snake_case CamelCase lrtdp"),
        (Tokens{{IDENTIFIER, "x"},
                {IDENTIFIER, "X"},
                {IDENTIFIER, "_"},
                {IDENTIFIER, "_x"},
                {IDENTIFIER, "x1"},
                {IDENTIFIER, "snake_case"},
                {IDENTIFIER, "CamelCase"},
                {IDENTIFIER, "lrtdp"}}));
}

TEST(LexerTests, test_integers)
{
    EXPECT_EQ(
        lex("0 42 007"),
        (Tokens{{INTEGER, "0"}, {INTEGER, "42"}, {INTEGER, "007"}}));
}

TEST(LexerTests, test_literal_suffixes)
{
    // A literal suffix directly after a number is a token of its own.
    EXPECT_EQ(
        lex("10_k 2_M 3_1 4__x"),
        (Tokens{{INTEGER, "10"},
                {LITERAL_SUFFIX, "_k"},
                {INTEGER, "2"},
                {LITERAL_SUFFIX, "_M"},
                {INTEGER, "3"},
                {LITERAL_SUFFIX, "_1"},
                {INTEGER, "4"},
                {LITERAL_SUFFIX, "__x"}}));
    EXPECT_EQ(
        lex("1.5_s .5_s 1._s 1e3_ms 1.5e-3_s"),
        (Tokens{{FLOAT, "1.5"},
                {LITERAL_SUFFIX, "_s"},
                {FLOAT, ".5"},
                {LITERAL_SUFFIX, "_s"},
                {FLOAT, "1."},
                {LITERAL_SUFFIX, "_s"},
                {FLOAT, "1e3"},
                {LITERAL_SUFFIX, "_ms"},
                {FLOAT, "1.5e-3"},
                {LITERAL_SUFFIX, "_s"}}));
}

TEST(LexerTests, test_literal_suffix_followed_by_punctuation)
{
    EXPECT_EQ(
        lex("f(10_k, 2_m)-3_g"),
        (Tokens{{IDENTIFIER, "f"},
                {OPENING_PARENTHESIS, "("},
                {INTEGER, "10"},
                {LITERAL_SUFFIX, "_k"},
                {COMMA, ","},
                {INTEGER, "2"},
                {LITERAL_SUFFIX, "_m"},
                {CLOSING_PARENTHESIS, ")"},
                {MINUS, "-"},
                {INTEGER, "3"},
                {LITERAL_SUFFIX, "_g"}}));
}

TEST(LexerTests, test_identifier_after_space_is_no_literal_suffix)
{
    EXPECT_EQ(
        lex("10 _k _k"),
        (Tokens{{INTEGER, "10"}, {IDENTIFIER, "_k"}, {IDENTIFIER, "_k"}}));
}

TEST(LexerTests, test_numbers_followed_by_operators)
{
    // A sign only belongs to a number directly after an 'e' or 'E'.
    EXPECT_EQ(
        lex("1-2+3"),
        (Tokens{{INTEGER, "1"},
                {MINUS, "-"},
                {INTEGER, "2"},
                {PLUS, "+"},
                {INTEGER, "3"}}));
    EXPECT_EQ(
        lex("1e-5-2"),
        (Tokens{{FLOAT, "1e-5"}, {MINUS, "-"}, {INTEGER, "2"}}));
}

TEST(LexerTests, test_floats_with_point)
{
    EXPECT_EQ(
        lex("1.5 .5 1. 0.25"),
        (Tokens{{FLOAT, "1.5"},
                {FLOAT, ".5"},
                {FLOAT, "1."},
                {FLOAT, "0.25"}}));
}

TEST(LexerTests, test_floats_with_exponent)
{
    EXPECT_EQ(
        lex("1e5 1e+5 1e-5 1.5e-3 .5e2 1.e5"),
        (Tokens{{FLOAT, "1e5"},
                {FLOAT, "1e+5"},
                {FLOAT, "1e-5"},
                {FLOAT, "1.5e-3"},
                {FLOAT, ".5e2"},
                {FLOAT, "1.e5"}}));
}

// Invalid numbers. Like the preprocessing numbers of C, the lexer reads the
// longest number-like sequence, which then has to be a valid number as a whole.

TEST(LexerTests, test_number_followed_by_word_character)
{
    // The regex lexer split these into a number and an identifier.
    for (const std::string_view text :
         {"10kb", "10k1", "10k_", "10kk", "10x", "123abc", "1.5x"}) {
        EXPECT_TRUE(has_error_description(text, "Invalid number"))
            << "Input: '" << text << "'";
    }
}

TEST(LexerTests, test_incomplete_exponent)
{
    // The regex lexer read the 'e' as the start of an identifier.
    for (const std::string_view text : {"1e", "1e+", "1e-", "1.5e", "2e+x"}) {
        EXPECT_TRUE(has_error_description(text, "Invalid number"))
            << "Input: '" << text << "'";
    }
}

TEST(LexerTests, test_exponent_is_lowercase_only)
{
    for (const std::string_view text : {"1E5", "1E+5", "1.5E-3"}) {
        EXPECT_TRUE(has_error_description(text, "Invalid number"))
            << "Input: '" << text << "'";
    }
}

TEST(LexerTests, test_literal_suffixes_start_with_underscore)
{
    // The integer suffixes k, m and g are no longer built in.
    for (const std::string_view text :
         {"10k", "10K", "2m", "2M", "3g", "3G", "1.5k", "1e3M", ".5g"}) {
        EXPECT_TRUE(has_error_description(text, "Invalid number"))
            << "Input: '" << text << "'";
    }
}

TEST(LexerTests, test_literal_suffix_is_an_identifier)
{
    for (const std::string_view text : {"10_k.5", "1_e+5", "1.5_s.5"}) {
        EXPECT_TRUE(has_error_description(text, "Invalid number"))
            << "Input: '" << text << "'";
    }
}

TEST(LexerTests, test_digit_separators)
{
    // The separators stay in the token.
    EXPECT_EQ(
        lex("1'000 1'000'000 1'2'3 12'34_k f(1'0)"),
        (Tokens{{INTEGER, "1'000"},
                {INTEGER, "1'000'000"},
                {INTEGER, "1'2'3"},
                {INTEGER, "12'34"},
                {LITERAL_SUFFIX, "_k"},
                {IDENTIFIER, "f"},
                {OPENING_PARENTHESIS, "("},
                {INTEGER, "1'0"},
                {CLOSING_PARENTHESIS, ")"}}));
}

TEST(LexerTests, test_digit_separators_stand_between_digits)
{
    // Floats have no separators.
    for (const std::string_view text : {"1'",
                                        "1''0",
                                        "1'_k",
                                        "1_k'0",
                                        "1'000.5",
                                        "1.0'5",
                                        "1'0e5",
                                        "1e1'0"}) {
        EXPECT_TRUE(has_error_description(text, "Invalid number"))
            << "Input: '" << text << "'";
    }

    // A separator cannot start a number.
    EXPECT_TRUE(has_error_description("'1", "Unable to recognize next token"));
}

TEST(LexerTests, test_number_with_several_points)
{
    // The regex lexer split '1..2' into the floats '1.' and '.2'.
    for (const std::string_view text : {"1..2", "1.2.3", ".5.5", "1.e5.5"}) {
        EXPECT_TRUE(has_error_description(text, "Invalid number"))
            << "Input: '" << text << "'";
    }
}

TEST(LexerTests, test_invalid_number_error_message)
{
    const auto error = lex_error("f(x=10kb)");
    ASSERT_TRUE(error.has_value());
    EXPECT_NE(error->find("Invalid number '10kb':\n"), std::string::npos)
        << *error;
    EXPECT_EQ(highlight_of(*error), "> f(x=10kb)\n      ^");
}

TEST(LexerTests, test_strings)
{
    EXPECT_EQ(
        lex(R"x("" "abc" "let x in y" "a, (b)")x"),
        (Tokens{{STRING, R"("")"},
                {STRING, R"("abc")"},
                {STRING, R"("let x in y")"},
                {STRING, R"x("a, (b)")x"}}));
}

TEST(LexerTests, test_string_escapes)
{
    // The token keeps the quotation marks and escapes unchanged.
    EXPECT_EQ(lex(R"("a\"b")"), (Tokens{{STRING, R"("a\"b")"}}));
    EXPECT_EQ(lex(R"("a\\b")"), (Tokens{{STRING, R"("a\\b")"}}));
    EXPECT_EQ(lex(R"("a\nb")"), (Tokens{{STRING, R"("a\nb")"}}));
    EXPECT_EQ(lex(R"("\\")"), (Tokens{{STRING, R"("\\")"}}));
}

TEST(LexerTests, test_string_with_line_break)
{
    EXPECT_EQ(lex("\"a\nb\""), (Tokens{{STRING, "\"a\nb\""}}));
}

TEST(LexerTests, test_string_followed_by_token)
{
    EXPECT_EQ(
        lex(R"(f("x",1))"),
        (Tokens{{IDENTIFIER, "f"},
                {OPENING_PARENTHESIS, "("},
                {STRING, R"("x")"},
                {COMMA, ","},
                {INTEGER, "1"},
                {CLOSING_PARENTHESIS, ")"}}));
}

// Whitespace

TEST(LexerTests, test_empty_input)
{
    EXPECT_EQ(lex(""), Tokens{});
}

TEST(LexerTests, test_whitespace_only_input)
{
    EXPECT_EQ(lex(" \t\n\r\v\f "), Tokens{});
}

TEST(LexerTests, test_whitespace_around_tokens)
{
    EXPECT_EQ(
        lex("\n\t x \r\n  y\t"),
        (Tokens{{IDENTIFIER, "x"}, {IDENTIFIER, "y"}}));
}

TEST(LexerTests, test_tokens_without_whitespace)
{
    EXPECT_EQ(
        lex("f(a=1,b=[x,-2.5])"),
        (Tokens{{IDENTIFIER, "f"},
                {OPENING_PARENTHESIS, "("},
                {IDENTIFIER, "a"},
                {EQUALS, "="},
                {INTEGER, "1"},
                {COMMA, ","},
                {IDENTIFIER, "b"},
                {EQUALS, "="},
                {OPENING_BRACKET, "["},
                {IDENTIFIER, "x"},
                {COMMA, ","},
                {MINUS, "-"},
                {FLOAT, "2.5"},
                {CLOSING_BRACKET, "]"},
                {CLOSING_PARENTHESIS, ")"}}));
}

// Identifiers that start with a keyword. The regex lexer split them
// into the keyword and the rest of the word.

TEST(LexerTests, test_identifiers_starting_with_let)
{
    EXPECT_EQ(
        lex("letter lettuce let1 let_x letX"),
        (Tokens{{IDENTIFIER, "letter"},
                {IDENTIFIER, "lettuce"},
                {IDENTIFIER, "let1"},
                {IDENTIFIER, "let_x"},
                {IDENTIFIER, "letX"}}));
}

TEST(LexerTests, test_identifiers_starting_with_in)
{
    EXPECT_EQ(
        lex("inner index in1 in_x inX"),
        (Tokens{{IDENTIFIER, "inner"},
                {IDENTIFIER, "index"},
                {IDENTIFIER, "in1"},
                {IDENTIFIER, "in_x"},
                {IDENTIFIER, "inX"}}));
}

TEST(LexerTests, test_identifiers_starting_with_true_or_false)
{
    EXPECT_EQ(
        lex("trueish true0 true_value falsey false_"),
        (Tokens{{IDENTIFIER, "trueish"},
                {IDENTIFIER, "true0"},
                {IDENTIFIER, "true_value"},
                {IDENTIFIER, "falsey"},
                {IDENTIFIER, "false_"}}));
}

TEST(LexerTests, test_identifiers_starting_with_infinity)
{
    EXPECT_EQ(
        lex("infinity_bound infinityK infinity2"),
        (Tokens{{IDENTIFIER, "infinity_bound"},
                {IDENTIFIER, "infinityK"},
                {IDENTIFIER, "infinity2"}}));
}

TEST(LexerTests, test_keywords_are_case_sensitive)
{
    EXPECT_EQ(
        lex("Let IN True FALSE Infinity"),
        (Tokens{{IDENTIFIER, "Let"},
                {IDENTIFIER, "IN"},
                {IDENTIFIER, "True"},
                {IDENTIFIER, "FALSE"},
                {IDENTIFIER, "Infinity"}}));
}

TEST(LexerTests, test_let_expression_with_keyword_prefixed_variable)
{
    EXPECT_EQ(
        lex("let letter := 1, index := 2 in f(letter, index)"),
        (Tokens{{LET, "let"},
                {IDENTIFIER, "letter"},
                {DEFINED_AS, ":="},
                {INTEGER, "1"},
                {COMMA, ","},
                {IDENTIFIER, "index"},
                {DEFINED_AS, ":="},
                {INTEGER, "2"},
                {IN, "in"},
                {IDENTIFIER, "f"},
                {OPENING_PARENTHESIS, "("},
                {IDENTIFIER, "letter"},
                {COMMA, ","},
                {IDENTIFIER, "index"},
                {CLOSING_PARENTHESIS, ")"}}));
}

// Errors

TEST(LexerTests, test_unknown_characters)
{
    for (const std::string_view text : {"#", "?", "!", "x & y", "a;b", "@"}) {
        EXPECT_TRUE(lex_error(text).has_value()) << "Input: '" << text << "'";
    }
}

TEST(LexerTests, test_lone_point)
{
    EXPECT_TRUE(lex_error(".").has_value());
    EXPECT_TRUE(lex_error("..").has_value());
    EXPECT_TRUE(lex_error(".e5").has_value());
}

TEST(LexerTests, test_unterminated_strings)
{
    EXPECT_TRUE(lex_error(R"(")").has_value());
    EXPECT_TRUE(lex_error(R"("abc)").has_value());
    EXPECT_TRUE(lex_error(R"("abc\")").has_value());
    EXPECT_TRUE(lex_error(R"("abc\)").has_value());
}

TEST(LexerTests, test_invalid_string_escapes)
{
    EXPECT_TRUE(lex_error(R"("a\tb")").has_value());
    EXPECT_TRUE(lex_error(R"("\x")").has_value());
}

// Error positions

TEST(LexerTests, test_error_position)
{
    const auto error = lex_error("a ? b");
    ASSERT_TRUE(error.has_value());
    EXPECT_EQ(highlight_of(*error), "> a ? b\n    ^");
}

TEST(LexerTests, test_error_position_after_leading_whitespace)
{
    // The regex lexer pointed at the whitespace before the invalid
    // character.
    const auto error = lex_error("  #");
    ASSERT_TRUE(error.has_value());
    EXPECT_EQ(highlight_of(*error), ">   #\n    ^");
}

TEST(LexerTests, test_error_position_of_unterminated_string)
{
    // The error points at the opening quotation mark.
    const auto error = lex_error(R"(f("abc)");
    ASSERT_TRUE(error.has_value());
    EXPECT_EQ(highlight_of(*error), "> f(\"abc\n    ^");
}

TEST(LexerTests, test_error_position_in_multi_line_input)
{
    // The regex lexer showed multi-line input as a single line.
    const auto error = lex_error("lrtdp(\n  heuristic = #\n)");
    ASSERT_TRUE(error.has_value());
    EXPECT_EQ(
        highlight_of(*error),
        "  lrtdp(\n"
        ">   heuristic = #\n"
        "                ^\n"
        "  )");
}

TEST(LexerTests, test_error_position_in_first_line)
{
    const auto error = lex_error("#\nx");
    ASSERT_TRUE(error.has_value());
    EXPECT_EQ(highlight_of(*error), "> #\n  ^\n  x");
}

TEST(LexerTests, test_arithmetic_operators)
{
    EXPECT_EQ(
        lex("1+2-3*4/5%6"),
        (Tokens{{INTEGER, "1"},
                {PLUS, "+"},
                {INTEGER, "2"},
                {MINUS, "-"},
                {INTEGER, "3"},
                {STAR, "*"},
                {INTEGER, "4"},
                {SLASH, "/"},
                {INTEGER, "5"},
                {PERCENT, "%"},
                {INTEGER, "6"}}));

    // A minus directly before '>' is an arrow.
    EXPECT_EQ(
        lex("1 - -2 -> x"),
        (Tokens{{INTEGER, "1"},
                {MINUS, "-"},
                {MINUS, "-"},
                {INTEGER, "2"},
                {ARROW, "->"},
                {IDENTIFIER, "x"}}));
}
