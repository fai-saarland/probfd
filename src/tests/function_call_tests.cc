#include <gtest/gtest.h>

#include "language/ast/decorated_expression.h"
#include "language/ast/expression.h"
#include "language/ast/expression_decorator.h"

#include "language/bytecode/emitter.h"
#include "language/bytecode/program.h"
#include "language/bytecode/virtual_machine.h"

#include "language/parser/syntax_analyzer.h"

#include "language/context.h"

#include "language/plugins/argument.h"
#include "language/plugins/plugin.h"
#include "language/plugins/raw_registry.h"
#include "language/plugins/registry.h"

#include <any>
#include <stdexcept>
#include <string>

using namespace language;

namespace {

constexpr auto combine = [](int a, int b) {
    if (a < 0) {
        throw std::invalid_argument("a must not be negative");
    }
    return a * 10 + b;
};

// combine(a, b=2) returns a * 10 + b.
class CombineFeature : public plugins::FunctionFeature<int, combine> {
public:
    CombineFeature()
        : FunctionFeature(
              "combine",
              plugins::Argument("a"),
              plugins::Argument("b", "", "2"))
    {
    }
};

constexpr auto wrap = [](int x) { return x; };

// wrap(x=combine(1)) returns x. Its default value calls a feature.
class WrapFeature : public plugins::FunctionFeature<int, wrap> {
public:
    WrapFeature()
        : FunctionFeature("wrap", plugins::Argument("x", "", "combine(1)"))
    {
    }
};

enum class Clash { COMBINE };

plugins::RawRegistry make_registry()
{
    plugins::RawRegistry raw_registry;
    raw_registry.insert_feature_plugin<CombineFeature>();
    raw_registry.insert_feature_plugin<WrapFeature>();
    return raw_registry;
}

int evaluate(const std::string& expression)
{
    const auto parsed = parser::tokenize_and_parse(expression);
    const auto decorated = ast::decorate(*parsed, make_registry());
    const bytecode::Program program = bytecode::compile(*decorated);
    return std::any_cast<int>(bytecode::execute(program));
}

// The message of the ContextError thrown by the evaluation.
std::string get_error(const std::string& expression)
{
    try {
        evaluate(expression);
    } catch (const ContextError& e) {
        return e.what();
    }

    ADD_FAILURE() << "Expected a ContextError for " << expression;
    return "";
}

} // namespace

TEST(FunctionCallTests, test_direct_call_of_feature_injects_defaults)
{
    EXPECT_EQ(evaluate("combine(1)"), 12);
    EXPECT_EQ(evaluate("combine(b=3, a=1)"), 13);
}

TEST(FunctionCallTests, test_call_of_variable_with_function_value)
{
    EXPECT_EQ(evaluate("let f := combine in f(1, 3)"), 13);
    EXPECT_EQ(evaluate("let f := combine, g := f in g(1, 3)"), 13);
}

TEST(FunctionCallTests, test_indirect_call)
{
    EXPECT_EQ(evaluate("(let f := combine in f)(1, 3)"), 13);
}

TEST(FunctionCallTests, test_call_of_parenthesized_feature_is_indirect)
{
    EXPECT_EQ(evaluate("(combine)(1, 3)"), 13);

    // The function value has no default values.
    const std::string message = get_error("(combine)(1)");
    EXPECT_NE(
        message.find("expects 2 arguments, but 1 were given"),
        std::string::npos)
        << message;
}

TEST(FunctionCallTests, test_parentheses_keep_the_value)
{
    EXPECT_EQ(evaluate("(combine(1))"), 12);
    EXPECT_EQ(evaluate("combine((1), ((3)))"), 13);
}

TEST(FunctionCallTests, test_variable_hides_feature)
{
    EXPECT_EQ(evaluate("let combine := combine in combine(1, 3)"), 13);

    // The function value has no default values.
    const std::string message =
        get_error("let combine := combine in combine(1)");
    EXPECT_NE(
        message.find("expects 2 arguments, but 1 were given"),
        std::string::npos)
        << message;
}

TEST(FunctionCallTests, test_call_of_function_value_rejects_keyword_arguments)
{
    const std::string message = get_error("let f := combine in f(1, b=3)");
    EXPECT_NE(
        message.find("cannot be called with keyword arguments"),
        std::string::npos)
        << message;
}

TEST(FunctionCallTests, test_call_of_non_function_is_an_error)
{
    const std::string message = get_error("let f := 1 in f()");
    EXPECT_NE(
        message.find("The callee of type 'int' is not a function."),
        std::string::npos)
        << message;
}

TEST(FunctionCallTests, test_function_value_has_function_type)
{
    const std::string message = get_error("combine(combine)");
    EXPECT_NE(
        message.find(
            "Cannot convert from type '(int, int) -> int' to type 'int'"),
        std::string::npos)
        << message;
}

TEST(FunctionCallTests, test_constructor_error_in_indirect_call_has_trace)
{
    const std::string message = get_error("let f := combine in f(-1, 3)");
    EXPECT_NE(message.find("Calling function value"), std::string::npos)
        << message;
    EXPECT_NE(message.find("Constructing feature 'combine'"), std::string::npos)
        << message;
    EXPECT_NE(message.find("a must not be negative"), std::string::npos)
        << message;
}

TEST(FunctionCallTests, test_enum_value_must_not_be_named_like_a_feature)
{
    plugins::RawRegistry raw_registry = make_registry();
    raw_registry.insert_enum_information<Clash>({{"combine", ""}});

    try {
        raw_registry.construct_registry();
        FAIL() << "Expected a registry error.";
    } catch (const std::runtime_error& e) {
        const std::string message = e.what();
        EXPECT_NE(
            message.find("The value 'combine' of the enum"),
            std::string::npos)
            << message;
    }
}

TEST(FunctionCallTests, test_default_value_calling_feature)
{
    EXPECT_EQ(evaluate("wrap()"), 12);
}

TEST(FunctionCallTests, test_variables_do_not_capture_names_in_defaults)
{
    // The default value of wrap is combine(1), and the variable is ignored.
    EXPECT_EQ(evaluate("let combine := 5 in wrap()"), 12);
    EXPECT_EQ(evaluate("let combine := 5 in combine"), 5);

    // Variables are visible again after the default value.
    EXPECT_EQ(evaluate("let x := 7 in combine(wrap(), x)"), 127);
}

TEST(ConditionalTests, test_condition_selects_branch)
{
    EXPECT_EQ(evaluate("if true then 1 else 2"), 1);
    EXPECT_EQ(evaluate("let c := false in if c then 1 else 2"), 2);
    EXPECT_EQ(evaluate("if true then if false then 1 else 2 else 3"), 2);
}

TEST(ConditionalTests, test_only_selected_branch_is_evaluated)
{
    EXPECT_EQ(evaluate("if true then combine(1) else combine(-1)"), 12);
    EXPECT_EQ(evaluate("if false then combine(-1) else combine(1)"), 12);
}

TEST(ConditionalTests, test_branches_may_define_variables)
{
    EXPECT_EQ(
        evaluate(
            "if false then let x := 1 in combine(x) "
            "else let y := 2 in combine(y, y)"),
        22);
}

TEST(ConditionalTests, test_conditional_function_value)
{
    EXPECT_EQ(evaluate("(if true then combine else combine)(1, 3)"), 13);
}

TEST(ConditionalTests, test_condition_must_be_bool)
{
    const std::string message = get_error("if 1 then 1 else 2");
    EXPECT_NE(
        message.find("Cannot convert from type 'int' to type 'bool'"),
        std::string::npos)
        << message;
}

TEST(ConditionalTests, test_branches_must_have_compatible_types)
{
    const std::string message = get_error("if true then 1 else combine");
    EXPECT_NE(
        message.find(
            "The branches of the conditional have the incompatible "
            "types 'int' and '(int, int) -> int'."),
        std::string::npos)
        << message;
}

TEST(ConditionalTests, test_else_branch_is_required)
{
    const std::string message = get_error("if true then 1");
    EXPECT_NE(
        message.find("Parsing 'else' after then-branch."),
        std::string::npos)
        << message;
}
