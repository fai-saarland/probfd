#include <gtest/gtest.h>

#include "language/ast/ast_pretty_printer.h"
#include "language/ast/expression.h"

#include "language/parser/syntax_analyzer.h"

#include <cstddef>
#include <sstream>
#include <string>

using namespace language;
using namespace language::ast;

namespace {

// Parses the text and prints the expression with the given indentation.
std::string pretty_print(const std::string& text, std::size_t indent = 0)
{
    const auto expression = parser::tokenize_and_parse(text);
    std::ostringstream out;
    AstPrettyPrinter printer(out, indent);
    printer(*expression);
    return out.str();
}

/*
  Expects that the text is printed as it is written and that the printed
  text is printed in the same way.
*/
void expect_printed_as_written(const std::string& text)
{
    const std::string printed = pretty_print(text);
    EXPECT_EQ(printed, text);
    EXPECT_EQ(pretty_print(printed), printed);
}

} // namespace

TEST(AstPrettyPrinterTests, test_calls)
{
    expect_printed_as_written("f()");
    expect_printed_as_written("a::b::f(1, x, key=g(), other=2)");
    expect_printed_as_written("::f(key=1)");
    expect_printed_as_written("f(1)(2, key=3)");
}

TEST(AstPrettyPrinterTests, test_literals_and_lists)
{
    expect_printed_as_written(
        R"([1, 2.5, "a \"b\"", true, false, infinity, x, a::y])");
    expect_printed_as_written("[]");
    expect_printed_as_written("[10_k, 1.5_s]");
}

TEST(AstPrettyPrinterTests, test_operators_keep_the_parentheses)
{
    expect_printed_as_written("-(1 + 2) * 3 % 4");
    expect_printed_as_written("1 - (2 - 3)");
    expect_printed_as_written("((1))");
    expect_printed_as_written("-x + -1");
}

TEST(AstPrettyPrinterTests, test_conditional_and_using)
{
    expect_printed_as_written("if c then f(1) else g(2)");
    expect_printed_as_written("using namespace a::b, c in f()");
    // The namespaces of a using-expression are always looked up in the global
    // namespace, so the syntax tree does not keep a leading '::'.
    EXPECT_EQ(
        pretty_print("using namespace ::a in f()"),
        "using namespace a in f()");
    expect_printed_as_written("using enum a::E, F in f(value)");
}

TEST(AstPrettyPrinterTests, test_lambdas)
{
    expect_printed_as_written("fun(x : int, y : a::T) -> int: x + y");
    expect_printed_as_written("fun(): 1");
    expect_printed_as_written("fun(x : int): if b then x else 0");
}

TEST(AstPrettyPrinterTests, test_convert)
{
    expect_printed_as_written("convert<double>(1 + 2)");
    expect_printed_as_written("convert<a::T>(f(x))");
}

TEST(AstPrettyPrinterTests, test_let_is_printed_on_several_lines)
{
    const std::string printed =
        pretty_print("let a := 1, b := f(a) in g(a, b)", 2);
    EXPECT_EQ(
        printed,
        "  let\n"
        "      a := 1,\n"
        "      b := f(a)\n"
        "  in\n"
        "      g(a, b)");
    EXPECT_EQ(pretty_print(printed, 2), printed);
}

TEST(AstPrettyPrinterTests, test_nested_let)
{
    const std::string printed =
        pretty_print("let a := 1 in let b := a in b", 0);
    EXPECT_EQ(
        printed,
        "let\n"
        "    a := 1\n"
        "in\n"
        "    let\n"
        "        b := a\n"
        "    in\n"
        "        b");
    EXPECT_EQ(pretty_print(printed), printed);
}

TEST(AstPrettyPrinterTests, test_let_within_a_line_is_indented_like_the_line)
{
    const std::string in_using =
        pretty_print("using namespace a in let x := 1 in x", 4);
    EXPECT_EQ(
        in_using,
        "    using namespace a in let\n"
        "        x := 1\n"
        "    in\n"
        "        x");
    EXPECT_EQ(pretty_print(in_using, 4), in_using);

    const std::string in_argument = pretty_print("f(let x := 1 in x)", 2);
    EXPECT_EQ(
        in_argument,
        "  f(let\n"
        "      x := 1\n"
        "  in\n"
        "      x)");
    EXPECT_EQ(pretty_print(in_argument, 2), in_argument);
}
