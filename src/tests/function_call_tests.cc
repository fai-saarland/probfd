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

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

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

// A move-only value, which counts the boxes that are alive.
struct Box {
    static inline int alive = 0;

    int value;

    explicit Box(int value)
        : value(value)
    {
        ++alive;
    }

    ~Box()
    {
        --alive;
    }

    Box(const Box&) = delete;
    Box& operator=(const Box&) = delete;
};

constexpr auto box = [](int value) { return std::make_unique<Box>(value); };

// box(value) returns the box of the value.
class BoxFeature : public plugins::FunctionFeature<std::unique_ptr<Box>, box> {
public:
    BoxFeature()
        : FunctionFeature("box", plugins::Argument("value"))
    {
    }
};

constexpr auto unbox = [](std::unique_ptr<Box> box) { return box->value; };

// unbox(box) returns the value of the box.
class UnboxFeature : public plugins::FunctionFeature<int, unbox> {
public:
    UnboxFeature()
        : FunctionFeature("unbox", plugins::Argument("box"))
    {
    }
};

constexpr auto sum = [](std::vector<std::unique_ptr<Box>> boxes) {
    int result = 0;
    for (const auto& box : boxes) {
        result += box->value;
    }
    return result;
};

// sum(boxes) returns the sum of the values of the boxes.
class SumFeature : public plugins::FunctionFeature<int, sum> {
public:
    SumFeature()
        : FunctionFeature("sum", plugins::Argument("boxes"))
    {
    }
};

// Tiny converts into Small, and Small into Large, but Tiny not into Large.
struct Tiny {
    int value;
};

struct Small {
    int value;

    explicit Small(Tiny tiny)
        : value(tiny.value * 10)
    {
    }

    explicit Small(int value)
        : value(value)
    {
    }
};

struct Large {
    int value;

    explicit Large(Small small)
        : value(small.value * 100)
    {
        if (small.value < 0) {
            throw std::invalid_argument("small must not be negative");
        }
    }

    explicit Large(int value)
        : value(value)
    {
    }
};

// Left and Right convert into each other.
struct Right;

struct Left {
    int value;

    explicit Left(int value)
        : value(value)
    {
    }

    explicit Left(const Right& right);
};

struct Right {
    int value;

    explicit Right(int value)
        : value(value)
    {
    }

    explicit Right(const Left& left)
        : value(left.value)
    {
    }
};

Left::Left(const Right& right)
    : value(right.value)
{
}

template <typename T>
class MakeFeature
    : public plugins::FunctionFeature<T, [](int value) { return T(value); }> {
public:
    explicit MakeFeature(const std::string& key)
        : MakeFeature::FunctionFeature(key, plugins::Argument("value"))
    {
    }
};

class TinyFeature : public MakeFeature<Tiny> {
public:
    TinyFeature()
        : MakeFeature("tiny")
    {
    }
};

class SmallFeature : public MakeFeature<Small> {
public:
    SmallFeature()
        : MakeFeature("small")
    {
    }
};

class LargeFeature : public MakeFeature<Large> {
public:
    LargeFeature()
        : MakeFeature("large")
    {
    }
};

class LeftFeature : public MakeFeature<Left> {
public:
    LeftFeature()
        : MakeFeature("left")
    {
    }
};

class RightFeature : public MakeFeature<Right> {
public:
    RightFeature()
        : MakeFeature("right")
    {
    }
};

constexpr auto measure = [](Large large) { return large.value; };

// measure(large) returns the value of the large.
class MeasureFeature : public plugins::FunctionFeature<int, measure> {
public:
    MeasureFeature()
        : FunctionFeature("measure", plugins::Argument("large"))
    {
    }
};

constexpr auto total = [](std::vector<Large> larges) {
    int result = 0;
    for (const Large& large : larges) {
        result += large.value;
    }
    return result;
};

// total(larges) returns the sum of the values of the larges.
class TotalFeature : public plugins::FunctionFeature<int, total> {
public:
    TotalFeature()
        : FunctionFeature("total", plugins::Argument("larges"))
    {
    }
};

enum class Clash { COMBINE };

plugins::RawRegistry make_registry()
{
    plugins::RawRegistry raw_registry;
    raw_registry.insert_feature_plugin<CombineFeature>();
    raw_registry.insert_feature_plugin<WrapFeature>();
    raw_registry.insert_feature_plugin<BoxFeature>();
    raw_registry.insert_feature_plugin<UnboxFeature>();
    raw_registry.insert_feature_plugin<SumFeature>();
    raw_registry.insert_feature_plugin<TinyFeature>();
    raw_registry.insert_feature_plugin<SmallFeature>();
    raw_registry.insert_feature_plugin<LargeFeature>();
    raw_registry.insert_feature_plugin<LeftFeature>();
    raw_registry.insert_feature_plugin<RightFeature>();
    raw_registry.insert_feature_plugin<MeasureFeature>();
    raw_registry.insert_feature_plugin<TotalFeature>();
    raw_registry.insert_conversion<Tiny, Small>();
    raw_registry.insert_conversion<Small, Large>();
    raw_registry.insert_conversion<Left, Right>();
    raw_registry.insert_conversion<Right, Left>();
    return raw_registry;
}

int evaluate(const std::string& expression)
{
    const auto parsed = parser::tokenize_and_parse(expression);
    const auto decorated = ast::decorate(*parsed, make_registry());
    const bytecode::Program program = bytecode::compile(*decorated);
    return bytecode::execute<int>(program);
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

namespace {
// Checks that every box is destroyed.
class MoveOnlyTests : public ::testing::Test {
protected:
    void TearDown() override
    {
        EXPECT_EQ(Box::alive, 0);
    }
};

// Expects that the expression uses the variable b with a box twice.
void expect_second_use_error(const std::string& expression)
{
    const std::string message = get_error(expression);
    EXPECT_NE(
        message.find("The value of the variable 'b' of type"),
        std::string::npos)
        << message;
    EXPECT_NE(
        message.find("cannot be copied, so the variable can only be used once"),
        std::string::npos)
        << message;
}
} // namespace

TEST_F(MoveOnlyTests, test_move_only_value_is_passed_on)
{
    EXPECT_EQ(evaluate("unbox(box(5))"), 5);
}

TEST_F(MoveOnlyTests, test_variable_with_move_only_value)
{
    EXPECT_EQ(evaluate("let b := box(5) in unbox(b)"), 5);
    EXPECT_EQ(evaluate("let b := box(5), c := b in unbox(c)"), 5);
}

TEST_F(MoveOnlyTests, test_list_of_move_only_values)
{
    EXPECT_EQ(evaluate("let b := box(2) in sum([box(1), b])"), 3);
}

TEST_F(MoveOnlyTests, test_function_value_with_move_only_values)
{
    EXPECT_EQ(evaluate("let f := unbox in f(box(3))"), 3);
}

TEST_F(MoveOnlyTests, test_move_only_variable_can_only_be_used_once)
{
    expect_second_use_error("let b := box(5) in combine(unbox(b), unbox(b))");
    expect_second_use_error(
        "let b := box(5) in combine(if true then unbox(b) else 0, unbox(b))");
}

TEST_F(MoveOnlyTests, test_variable_moved_in_one_branch)
{
    EXPECT_EQ(evaluate("let b := box(5) in if true then unbox(b) else 0"), 5);
    EXPECT_EQ(evaluate("let b := box(5) in if false then unbox(b) else 0"), 0);
}

TEST_F(MoveOnlyTests, test_variable_moved_in_both_branches)
{
    EXPECT_EQ(
        evaluate(
            "let b := box(5) in "
            "if false then unbox(b) else combine(unbox(b))"),
        52);
}

TEST_F(MoveOnlyTests, test_values_are_destroyed_after_error)
{
    // The box of b is in the list when combine fails.
    const std::string message =
        get_error("let b := box(5) in sum([b, box(combine(-1))])");
    EXPECT_NE(message.find("a must not be negative"), std::string::npos)
        << message;
}

TEST(ConversionTests, test_registered_conversion)
{
    EXPECT_EQ(evaluate("measure(small(3))"), 300);
    EXPECT_EQ(evaluate("let s := small(3) in measure(s)"), 300);
}

TEST(ConversionTests, test_lists_convert_their_elements)
{
    EXPECT_EQ(evaluate("total([small(1), small(2)])"), 300);
    EXPECT_EQ(evaluate("total([small(1), large(5)])"), 105);
}

TEST(ConversionTests, test_common_type_of_conditional)
{
    EXPECT_EQ(evaluate("measure(if true then small(1) else large(5))"), 100);
    EXPECT_EQ(evaluate("measure(if false then small(1) else large(5))"), 5);
}

TEST(ConversionTests, test_conversions_are_not_chained)
{
    const std::string message = get_error("measure(tiny(1))");
    EXPECT_NE(message.find("Cannot convert from type"), std::string::npos)
        << message;
}

TEST(ConversionTests, test_common_type_needs_direct_conversions)
{
    // Large is the last candidate, but Tiny does not convert into it.
    const std::string message =
        get_error("total([tiny(1), small(2), large(3)])");
    EXPECT_NE(
        message.find("List contains elements of different types"),
        std::string::npos)
        << message;
}

TEST(ConversionTests, test_mutual_conversions_are_ambiguous)
{
    const std::string message = get_error("[left(1), right(2)]");
    EXPECT_NE(
        message.find("List contains elements of different types"),
        std::string::npos)
        << message;
}

TEST(ConversionTests, test_conversion_error_is_reported_with_trace)
{
    const std::string message = get_error("measure(small(-1))");
    EXPECT_NE(message.find("small must not be negative"), std::string::npos)
        << message;
    EXPECT_NE(message.find("Converting constructed value"), std::string::npos)
        << message;
}

TEST(ConversionTests, test_invalid_conversions_are_registry_errors)
{
    const auto expect_error = [](const plugins::RawRegistry& raw_registry,
                                 const std::string& expected) {
        try {
            raw_registry.construct_registry();
            ADD_FAILURE() << "Expected a registry error.";
        } catch (const std::runtime_error& e) {
            EXPECT_NE(std::string(e.what()).find(expected), std::string::npos)
                << e.what();
        }
    };

    plugins::RawRegistry same_type;
    same_type.insert_conversion<Small, Small>();
    expect_error(same_type, "converts into the same type");

    plugins::RawRegistry list_type;
    list_type.insert_conversion<int, std::vector<int>>();
    expect_error(list_type, "is not between basic, feature and enum types");

    plugins::RawRegistry other_function;
    other_function.insert_conversion<int, double>();
    expect_error(other_function, "Multiple conversions are defined");
}
