#include <gtest/gtest.h>

#include "language/parser/syntax_analyzer.h"

#include "language/ast/expressions.h"

#include "language/context.h"

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace language;
using namespace language::ast;

namespace {

/*
  Parses the text. Fails the current test if the parser reports an error, and
  returns nullptr then.
*/
std::unique_ptr<Expression> parse(const std::string& text)
{
    try {
        return parser::tokenize_and_parse(text);
    } catch (const ContextError& error) {
        ADD_FAILURE() << "Unexpected parser error for '" << text << "':\n"
                      << error.what();
    }
    return nullptr;
}

/*
  Returns the message of the error the parser reports for the text, or
  std::nullopt if the text is parsed without an error.
*/
std::optional<std::string> parse_error(const std::string& text)
{
    try {
        parser::tokenize_and_parse(text);
    } catch (const ContextError& error) {
        return error.what();
    }
    return std::nullopt;
}

// The parameters of the lambda as pairs of their names and type names.
std::vector<std::pair<std::string, std::string>>
get_parameters(const LambdaExpression& lambda)
{
    std::vector<std::pair<std::string, std::string>> result;
    for (const LambdaParameter& parameter : lambda.get_parameters()) {
        result.emplace_back(parameter.name, parameter.type.to_string());
    }
    return result;
}

using Parameters = std::vector<std::pair<std::string, std::string>>;

TEST(ParserTests, test_lambda)
{
    const auto parsed =
        parse("fun(seed : int, verbosity : utils::Verbosity) -> int: seed");
    const auto* lambda = dynamic_cast<const LambdaExpression*>(parsed.get());
    ASSERT_NE(lambda, nullptr);

    EXPECT_EQ(
        get_parameters(*lambda),
        (Parameters{{"seed", "int"}, {"verbosity", "utils::Verbosity"}}));
    EXPECT_EQ(lambda->get_return_type()->to_string(), "int");

    const auto* body =
        dynamic_cast<const IdentifierExpression*>(&lambda->get_body());
    ASSERT_NE(body, nullptr);
    EXPECT_EQ(body->get_identifier().to_string(), "seed");
}

TEST(ParserTests, test_lambda_without_parameters)
{
    const auto parsed = parse("fun() -> bool: true");
    const auto* lambda = dynamic_cast<const LambdaExpression*>(parsed.get());
    ASSERT_NE(lambda, nullptr);

    EXPECT_TRUE(lambda->get_parameters().empty());
    EXPECT_EQ(lambda->get_return_type()->to_string(), "bool");
    EXPECT_NE(
        dynamic_cast<const LiteralExpression*>(&lambda->get_body()),
        nullptr);
}

TEST(ParserTests, test_lambda_without_return_type)
{
    const auto parsed = parse("fun(x : int): x");
    const auto* lambda = dynamic_cast<const LambdaExpression*>(parsed.get());
    ASSERT_NE(lambda, nullptr);

    EXPECT_EQ(get_parameters(*lambda), (Parameters{{"x", "int"}}));
    EXPECT_FALSE(lambda->get_return_type());
    EXPECT_NE(
        dynamic_cast<const IdentifierExpression*>(&lambda->get_body()),
        nullptr);

    const auto without_parameters = parse("fun(): 1");
    const auto* constant =
        dynamic_cast<const LambdaExpression*>(without_parameters.get());
    ASSERT_NE(constant, nullptr);
    EXPECT_FALSE(constant->get_return_type());
}

TEST(ParserTests, test_type_names_are_named_like_identifiers)
{
    const auto parsed =
        parse("fun(x : ::downward::utils::Verbosity) -> a::b::T: x");
    const auto* lambda = dynamic_cast<const LambdaExpression*>(parsed.get());
    ASSERT_NE(lambda, nullptr);

    const QualifiedName& parameter_type = lambda->get_parameters()[0].type;
    EXPECT_TRUE(parameter_type.absolute);
    EXPECT_EQ(
        parameter_type.qualifiers,
        (std::vector<std::string>{"downward", "utils"}));
    EXPECT_EQ(parameter_type.name, "Verbosity");

    ASSERT_TRUE(lambda->get_return_type());
    const QualifiedName& return_type = *lambda->get_return_type();
    EXPECT_FALSE(return_type.absolute);
    EXPECT_EQ(return_type.to_string(), "a::b::T");
}

TEST(ParserTests, test_lambda_body_extends_as_far_as_possible)
{
    const auto call = parse("fun(x : int) -> int: f(x)");
    const auto* lambda = dynamic_cast<const LambdaExpression*>(call.get());
    ASSERT_NE(lambda, nullptr);
    EXPECT_NE(
        dynamic_cast<const DirectFunctionCallExpression*>(&lambda->get_body()),
        nullptr);

    const auto let = parse("fun(x : int) -> int: let y := x in y");
    lambda = dynamic_cast<const LambdaExpression*>(let.get());
    ASSERT_NE(lambda, nullptr);
    EXPECT_NE(dynamic_cast<const LetExpression*>(&lambda->get_body()), nullptr);
}

TEST(ParserTests, test_nested_lambda)
{
    const auto parsed = parse("fun(x : int) -> int: fun(y : int) -> int: y");
    const auto* lambda = dynamic_cast<const LambdaExpression*>(parsed.get());
    ASSERT_NE(lambda, nullptr);

    const auto* inner =
        dynamic_cast<const LambdaExpression*>(&lambda->get_body());
    ASSERT_NE(inner, nullptr);
    EXPECT_EQ(get_parameters(*inner), (Parameters{{"y", "int"}}));
}

TEST(ParserTests, test_lambda_as_argument)
{
    // The body ends before the comma, which separates the arguments.
    const auto parsed = parse("f(fun(x : int) -> int: x, 1)");
    const auto* call =
        dynamic_cast<const DirectFunctionCallExpression*>(parsed.get());
    ASSERT_NE(call, nullptr);
    ASSERT_EQ(call->get_positional_arguments().size(), 2);
    EXPECT_NE(
        dynamic_cast<const LambdaExpression*>(
            call->get_positional_arguments()[0].get()),
        nullptr);
}

TEST(ParserTests, test_lambda_in_using_expression)
{
    const auto parsed = parse(
        "using namespace downward in fun(seed : int, verbosity : "
        "utils::Verbosity) -> int: seed");
    const auto* using_expression =
        dynamic_cast<const UsingExpression*>(parsed.get());
    ASSERT_NE(using_expression, nullptr);
    EXPECT_NE(
        dynamic_cast<const LambdaExpression*>(
            &using_expression->get_nested_value()),
        nullptr);
}

TEST(ParserTests, test_invalid_lambdas)
{
    for (const std::string text : {"fun",
                                   "fun x",
                                   "fun(x) -> int: x",
                                   "fun(x : int) int: x",
                                   "fun(x : int) x",
                                   "fun(x : int) -> int x",
                                   "fun(x : int) -> : x",
                                   "fun(x : int) -> int:",
                                   "fun(x : int,) -> int: x",
                                   "fun(x : int y : int) -> int: x",
                                   "fun(: int) -> int: 1",
                                   "fun(x : list of int) -> int: x",
                                   "fun(x : int) -> (int): x",
                                   "fun(x : int) -> int := x",
                                   "fun(fun : int) -> int: 1"}) {
        EXPECT_TRUE(parse_error(text).has_value()) << "Input: '" << text << "'";
    }
}

TEST(ParserTests, test_trailing_comma_error_message)
{
    const auto error = parse_error("fun(x : int,) -> int: x");
    ASSERT_TRUE(error.has_value());
    EXPECT_NE(error->find("Trailing commas are forbidden."), std::string::npos)
        << *error;
}

} // namespace
