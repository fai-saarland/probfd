#include <gtest/gtest.h>

#include "language/ast/expression.h"
#include "language/semantics/decorated_expression.h"
#include "language/semantics/expression_decorator.h"
#include "language/semantics/type_registry.h"

#include "language/bytecode/emitter.h"
#include "language/bytecode/program.h"
#include "language/bytecode/virtual_machine.h"

#include "language/parser/syntax_analyzer.h"

#include "language/context.h"

#include "downward_cli/utils/byte_literal_suffixes.h"

#include "downward/utils/byte_units.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/literal_suffixes.h"
#include "language/plugins/registry.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <format>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace language::bindings;
using namespace language;

namespace {

constexpr auto combine = [](int a, int b) {
    if (a < 0) {
        throw std::invalid_argument("a must not be negative");
    }
    return a * 10 + b;
};

// combine(a, b=2) returns a * 10 + b.
class CombineFeature : public bindings::FunctionFeature<int, combine> {
public:
    CombineFeature()
        : FunctionFeature(
              "combine",
              bindings::Argument("a"),
              bindings::Argument("b", "", "2"))
    {
    }
};

constexpr auto wrap = [](int x) { return x; };

// wrap(x=combine(1)) returns x. Its default value calls a feature.
class WrapFeature : public bindings::FunctionFeature<int, wrap> {
public:
    WrapFeature()
        : FunctionFeature("wrap", bindings::Argument("x", "", "combine(1)"))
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
class BoxFeature : public bindings::FunctionFeature<std::unique_ptr<Box>, box> {
public:
    BoxFeature()
        : FunctionFeature("box", bindings::Argument("value"))
    {
    }
};

constexpr auto unbox = [](std::unique_ptr<Box> box) { return box->value; };

// unbox(box) returns the value of the box.
class UnboxFeature : public bindings::FunctionFeature<int, unbox> {
public:
    UnboxFeature()
        : FunctionFeature("unbox", bindings::Argument("box"))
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
class SumFeature : public bindings::FunctionFeature<int, sum> {
public:
    SumFeature()
        : FunctionFeature("sum", bindings::Argument("boxes"))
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
    : public bindings::FunctionFeature<T, [](int value) { return T(value); }> {
public:
    explicit MakeFeature(const std::string& key)
        : MakeFeature::FunctionFeature(key, bindings::Argument("value"))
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
class MeasureFeature : public bindings::FunctionFeature<int, measure> {
public:
    MeasureFeature()
        : FunctionFeature("measure", bindings::Argument("large"))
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
class TotalFeature : public bindings::FunctionFeature<int, total> {
public:
    TotalFeature()
        : FunctionFeature("total", bindings::Argument("larges"))
    {
    }
};

plugins::Registry make_registry()
{
    plugins::Registry registry;
    registry.insert_feature_plugin<CombineFeature>();
    registry.insert_feature_plugin<WrapFeature>();
    registry.insert_feature_plugin<BoxFeature>();
    registry.insert_feature_plugin<UnboxFeature>();
    registry.insert_feature_plugin<SumFeature>();
    registry.insert_feature_plugin<TinyFeature>();
    registry.insert_feature_plugin<SmallFeature>();
    registry.insert_feature_plugin<LargeFeature>();
    registry.insert_feature_plugin<LeftFeature>();
    registry.insert_feature_plugin<RightFeature>();
    registry.insert_feature_plugin<MeasureFeature>();
    registry.insert_feature_plugin<TotalFeature>();
    registry.insert_conversion<Tiny, Small>();
    registry.insert_conversion<Small, Large>();
    registry.insert_conversion<Left, Right>();
    registry.insert_conversion<Right, Left>();
    return registry;
}

int evaluate(const std::string& expression)
{
    const auto parsed = parser::tokenize_and_parse(expression);
    const auto decorated = semantics::decorate(*parsed, make_registry());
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

TEST(FunctionCallTests, test_result_type_is_checked)
{
    const auto parsed = parser::tokenize_and_parse("combine(1)");
    semantics::TypeRegistry& types = *semantics::TypeRegistry::instance();

    EXPECT_NO_THROW(
        semantics::decorate(*parsed, make_registry(), types.get_type<int>()));

    try {
        semantics::decorate(*parsed, make_registry(), types.get_type<double>());
        ADD_FAILURE() << "Expected a ContextError";
    } catch (const ContextError& e) {
        EXPECT_NE(
            std::string(e.what()).find(
                "The expression has the type 'int', but must have the type "
                "'double'."),
            std::string::npos)
            << e.what();
    }
}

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
    const auto expect_error = [](const auto& insert,
                                 const std::string& expected) {
        try {
            plugins::Registry registry;
            insert(registry);
            ADD_FAILURE() << "Expected a registry error.";
        } catch (const std::runtime_error& e) {
            EXPECT_NE(std::string(e.what()).find(expected), std::string::npos)
                << e.what();
        }
    };

    expect_error(
        [](plugins::Registry& registry) {
            registry.insert_conversion<Small, Small>();
        },
        "converts into the same type");

    expect_error(
        [](plugins::Registry& registry) {
            registry.insert_conversion<int, std::vector<int>>();
        },
        "is not between basic, feature and enum types");

    expect_error(
        [](plugins::Registry& registry) {
            registry.insert_conversion<int, double>();
        },
        "Multiple conversions are defined");
}

namespace {

template <std::size_t L>
struct FixedString {
    char chars[L];

    constexpr FixedString(const char (&string)[L])
    {
        std::copy_n(string, L, chars);
    }
};

template <int N>
constexpr auto value_of = [](int x) { return N * 10 + x; };

// A feature that returns N * 10 + x, with the given default value for x.
template <int N, FixedString key, FixedString default_value = "0">
class ValueFeature : public bindings::FunctionFeature<int, value_of<N>> {
public:
    ValueFeature()
        : ValueFeature::FunctionFeature(
              key.chars,
              bindings::Argument("x", "", default_value.chars))
    {
    }
};

plugins::Registry make_namespace_registry()
{
    plugins::Registry registry;
    registry.insert_feature_plugin<CombineFeature>();
    registry.insert_feature_plugin<ValueFeature<1, "value">>();
    registry.insert_feature_plugin<ValueFeature<2, "value">>("a");
    registry.insert_feature_plugin<ValueFeature<3, "value">>("a", "b");
    registry.insert_feature_plugin<ValueFeature<4, "value">>("c");
    registry.insert_feature_plugin<ValueFeature<5, "only">>("a");
    registry.insert_feature_plugin<ValueFeature<0, "wrap", "value()">>(
        "a",
        "b");
    registry.insert_feature_plugin<ValueFeature<0, "shift", "value()">>("a");
    registry.insert_feature_plugin<ValueFeature<0, "top", "only()">>("a");
    registry.insert_feature_plugin<ValueFeature<0, "global", "value()">>();
    registry.insert_feature_plugin<ValueFeature<6, "g">>("e");
    registry.insert_feature_plugin<ValueFeature<11, "twin">>("a");
    registry.insert_feature_plugin<ValueFeature<12, "twin">>("c");
    registry.insert_feature_plugin<ValueFeature<7, "h">>("a", "e");
    registry.insert_feature_plugin<ValueFeature<0, "outer_e", "::e::g()">>("a");
    registry.insert_feature_plugin<ValueFeature<0, "inner_e", "e::h()">>("a");
    registry.insert_feature_plugin<ValueFeature<0, "hidden_e", "e::g()">>("a");
    registry.insert_feature_plugin<ValueFeature<0, "nested", "b::value()">>(
        "a");
    return registry;
}

int evaluate_with_namespaces(const std::string& expression)
{
    const auto parsed = parser::tokenize_and_parse(expression);
    const auto decorated =
        semantics::decorate(*parsed, make_namespace_registry());
    const bytecode::Program program = bytecode::compile(*decorated);
    return bytecode::execute<int>(program);
}

// Prints the decorated expression, with the features of the namespace registry.
std::string
print_with_namespaces(const std::string& expression, std::size_t indent = 0)
{
    const auto parsed = parser::tokenize_and_parse(expression);
    const auto decorated =
        semantics::decorate(*parsed, make_namespace_registry());
    std::ostringstream out;
    decorated->print(out, indent);
    return out.str();
}

std::string get_namespace_error(const std::string& expression)
{
    try {
        evaluate_with_namespaces(expression);
    } catch (const ContextError& e) {
        return e.what();
    }

    ADD_FAILURE() << "Expected a ContextError for " << expression;
    return "";
}

// Expects that the insertions into a registry throw a registry error.
template <typename F>
void expect_registry_error(const F& insert, const std::string& expected)
{
    try {
        plugins::Registry registry;
        insert(registry);
        ADD_FAILURE() << "Expected a registry error.";
    } catch (const std::runtime_error& e) {
        EXPECT_NE(std::string(e.what()).find(expected), std::string::npos)
            << e.what();
    }
}

} // namespace

TEST(NamespaceTests, test_qualified_names)
{
    EXPECT_EQ(evaluate_with_namespaces("value()"), 10);
    EXPECT_EQ(evaluate_with_namespaces("a::value()"), 20);
    EXPECT_EQ(evaluate_with_namespaces("a::b::value(1)"), 31);
    EXPECT_EQ(evaluate_with_namespaces("a :: b :: value(x=2)"), 32);
    EXPECT_EQ(evaluate_with_namespaces("::value()"), 10);
    EXPECT_EQ(evaluate_with_namespaces("::a::only()"), 50);
}

TEST(NamespaceTests, test_qualified_feature_as_value)
{
    EXPECT_EQ(evaluate_with_namespaces("let f := a::only in f(1)"), 51);
    EXPECT_EQ(evaluate_with_namespaces("let f := ::c::value in f(2)"), 42);
}

TEST(NamespaceTests, test_qualified_names_never_name_variables)
{
    EXPECT_EQ(evaluate_with_namespaces("let value := 7 in value"), 7);
    EXPECT_EQ(evaluate_with_namespaces("let value := 7 in a::value()"), 20);
    EXPECT_EQ(evaluate_with_namespaces("let value := 7 in ::value()"), 10);
}

TEST(NamespaceTests, test_using)
{
    EXPECT_EQ(evaluate_with_namespaces("using namespace a in only()"), 50);
    EXPECT_EQ(evaluate_with_namespaces("using namespace ::a in only()"), 50);
    EXPECT_EQ(evaluate_with_namespaces("using namespace a in b::value()"), 30);
    EXPECT_EQ(
        evaluate_with_namespaces("using namespace c, a, a::b in wrap(only())"),
        50);
    EXPECT_EQ(evaluate_with_namespaces("using namespace a in ::value()"), 10);
}

TEST(NamespaceTests, test_using_is_scoped)
{
    const std::string message =
        get_namespace_error("combine(using namespace a in only(), only())");
    EXPECT_NE(message.find("Undeclared symbol 'only'"), std::string::npos)
        << message;
}

TEST(NamespaceTests, test_using_makes_names_ambiguous)
{
    // As in C++, the features of the namespace and the global namespace are
    // candidates alike.
    const std::string message =
        get_namespace_error("using namespace a in value()");
    EXPECT_NE(
        message.find(
            "The name 'value' is ambiguous. It may name 'a::value', 'value'."),
        std::string::npos)
        << message;

    // A variable hides the features.
    EXPECT_EQ(
        evaluate_with_namespaces(
            "let value := 7 in using namespace a in value"),
        7);
}

TEST(NamespaceTests, test_same_name_in_two_using_namespaces)
{
    // As in C++, the namespaces only make a name ambiguous where it is used.
    EXPECT_EQ(evaluate_with_namespaces("using namespace a, c in 1"), 1);

    const std::string message =
        get_namespace_error("using namespace a, c in twin()");
    EXPECT_NE(
        message.find(
            "The name 'twin' is ambiguous. It may name 'a::twin', 'c::twin'."),
        std::string::npos)
        << message;

    // The namespaces of nested using-expressions are candidates alike.
    EXPECT_NE(
        get_namespace_error("using namespace a in using namespace c in twin()")
            .find("The name 'twin' is ambiguous."),
        std::string::npos);

    // Qualified names, variables and a namespace named twice resolve it.
    EXPECT_EQ(
        evaluate_with_namespaces("using namespace a, c in a::twin()"),
        110);
    EXPECT_EQ(
        evaluate_with_namespaces("using namespace a, c in c::twin()"),
        120);
    EXPECT_EQ(
        evaluate_with_namespaces(
            "let twin := 7 in using namespace a, c in twin"),
        7);
    EXPECT_EQ(evaluate_with_namespaces("using namespace a, a in twin()"), 110);
}

TEST(NamespaceTests, test_default_values_are_looked_up_in_namespace)
{
    EXPECT_EQ(evaluate_with_namespaces("a::b::wrap()"), 30);
    EXPECT_EQ(evaluate_with_namespaces("a::shift()"), 20);
    EXPECT_EQ(evaluate_with_namespaces("a::top()"), 50);

    // The using-expressions at the call are not visible in default values.
    EXPECT_EQ(evaluate_with_namespaces("using namespace a in global()"), 10);
    EXPECT_EQ(evaluate_with_namespaces("let value := 7 in a::shift()"), 20);
}

TEST(NamespaceTests, test_printed_default_values)
{
    // The default values are printed as arguments, with qualified names.
    EXPECT_EQ(print_with_namespaces("a::shift()"), "a::shift(x=a::value(x=0))");
    EXPECT_EQ(print_with_namespaces("a::top()"), "a::top(x=a::only(x=0))");
    EXPECT_EQ(
        print_with_namespaces("using namespace a in shift(3)"),
        "a::shift(x=3)");
    EXPECT_EQ(print_with_namespaces("combine(1)"), "combine(a=1, b=2)");
}

TEST(PrintTests, test_let_and_lambda_are_parenthesized_only_as_operands)
{
    EXPECT_EQ(
        print_with_namespaces("let f := fun(x : int): -x in f(1)"),
        "let\n    f := fun(x : int) -> int: -x\nin\n    f(1)");
    EXPECT_EQ(
        print_with_namespaces("let x := 1 in x + 2"),
        "let\n    x := 1\nin\n    x + 2");
    EXPECT_EQ(
        print_with_namespaces("1 + (let x := 2 in x)"),
        "1 + (let\n    x := 2\nin\n    x)");
    EXPECT_EQ(
        print_with_namespaces("combine(if true then 1 else 2)"),
        "combine(a=if true then 1 else 2, b=2)");
}

TEST(PrintTests, test_let_within_a_line_is_indented_like_the_line)
{
    EXPECT_EQ(
        print_with_namespaces("combine(let x := 1 in x)", 4),
        "    combine(a=let\n"
        "        x := 1\n"
        "    in\n"
        "        x, b=2)");
    EXPECT_EQ(
        print_with_namespaces("let y := (let x := 1 in x) in y", 2),
        "  let\n"
        "      y := let\n"
        "          x := 1\n"
        "      in\n"
        "          x\n"
        "  in\n"
        "      y");
}

TEST(NamespaceTests, test_qualifier_is_looked_up_as_namespace)
{
    // In a, the namespace e is a::e, which hides ::e.
    EXPECT_EQ(evaluate_with_namespaces("a::inner_e()"), 70);
    EXPECT_EQ(evaluate_with_namespaces("a::outer_e()"), 60);
    EXPECT_EQ(evaluate_with_namespaces("a::nested()"), 30);

    // As in C++, e::g is not looked up in ::e once e names a::e.
    std::string message = get_namespace_error("a::hidden_e()");
    EXPECT_NE(message.find("Undeclared symbol 'e::g'"), std::string::npos)
        << message;

    // The namespace names of the using-expressions can be ambiguous, too.
    message = get_namespace_error("using namespace a in e::g()");
    EXPECT_NE(
        message.find("The name 'e' is ambiguous. It may name 'a::e', 'e'."),
        std::string::npos)
        << message;
    EXPECT_EQ(evaluate_with_namespaces("using namespace a in ::e::g()"), 60);

    message = get_namespace_error("x::f()");
    EXPECT_NE(
        message.find("Undeclared namespace or enum 'x'"),
        std::string::npos)
        << message;
}

TEST(NamespaceTests, test_undeclared_names)
{
    std::string message = get_namespace_error("only()");
    EXPECT_NE(message.find("Undeclared symbol 'only'"), std::string::npos)
        << message;

    message = get_namespace_error("a::nothing");
    EXPECT_NE(message.find("Undeclared symbol 'a::nothing'"), std::string::npos)
        << message;

    message = get_namespace_error("::only()");
    EXPECT_NE(message.find("Undeclared symbol '::only'"), std::string::npos)
        << message;

    message = get_namespace_error("using namespace nowhere in 1");
    EXPECT_NE(message.find("Undeclared namespace 'nowhere'"), std::string::npos)
        << message;

    // A namespace exists if a feature is declared in a nested namespace.
    EXPECT_EQ(evaluate_with_namespaces("using namespace a::b in 1"), 1);
}

TEST(NamespaceTests, test_invalid_namespaces_are_registry_errors)
{
    expect_registry_error(
        [](plugins::Registry& registry) {
            registry.insert_feature_plugin<ValueFeature<1, "value">>("a::b");
        },
        "The namespace component 'a::b' of the feature 'value' is not an "
        "identifier or is a keyword.");

    expect_registry_error(
        [](plugins::Registry& registry) {
            registry.insert_feature_plugin<ValueFeature<1, "value">>("a", "");
        },
        "The namespace component '' of the feature 'value'");

    // A keyword could not be named in an expression.
    expect_registry_error(
        [](plugins::Registry& registry) {
            registry.insert_feature_plugin<ValueFeature<1, "value">>(
                "a",
                "let");
        },
        "The namespace component 'let' of the feature 'value' is not an "
        "identifier or is a keyword.");

    // Identifiers that merely start with a keyword are fine.
    plugins::Registry starts_with_keyword;
    // The template arguments are parenthesized for the macro.
    EXPECT_NO_THROW(
        (starts_with_keyword.insert_feature_plugin<ValueFeature<1, "value">>(
            "letter",
            "index")));

    expect_registry_error(
        [](plugins::Registry& registry) {
            registry.insert_feature_plugin<ValueFeature<1, "a">>();
            registry.insert_feature_plugin<ValueFeature<2, "value">>("a", "b");
        },
        "The namespace 'a' has the same name as a feature.");

    expect_registry_error(
        [](plugins::Registry& registry) {
            registry.insert_feature_plugin<ValueFeature<1, "value">>("a");
            registry.insert_feature_plugin<ValueFeature<2, "value">>("a");
        },
        "Multiple features are defined for the key 'a::value'.");
}

namespace {

enum class Mode { FAST, SLOW };
enum class Level { LOW, HIGH, SLOW };
enum class Flag { OFF, ON };

template <typename E>
constexpr auto index_of = [](E value) { return static_cast<int>(value); };

// A feature that returns the index of its enum argument.
template <typename E, FixedString key>
class IndexFeature : public bindings::FunctionFeature<int, index_of<E>> {
public:
    IndexFeature()
        : IndexFeature::FunctionFeature(key.chars, bindings::Argument("value"))
    {
    }
};

// level_default(value=Level::high) in the namespace cfg.
class LevelDefaultFeature
    : public bindings::FunctionFeature<int, index_of<Level>> {
public:
    LevelDefaultFeature()
        : FunctionFeature(
              "level_default",
              bindings::Argument("value", "", "Level::high"))
    {
    }
};

constexpr auto total_modes = [](std::vector<Mode> modes) {
    int result = 0;
    for (const Mode mode : modes) {
        result += static_cast<int>(mode) + 1;
    }
    return result;
};

class TotalModesFeature : public bindings::FunctionFeature<int, total_modes> {
public:
    TotalModesFeature()
        : FunctionFeature("total_modes", bindings::Argument("modes"))
    {
    }
};

plugins::Registry make_enum_registry()
{
    plugins::Registry registry;
    registry.insert_enum_information<Mode>(
        {"Mode"},
        {{"fast", ""}, {"slow", ""}});
    registry.insert_enum_information<Level>(
        {"cfg", "Level"},
        {{"low", ""}, {"high", ""}, {"slow", ""}});
    registry.insert_enum_information<Flag>(
        {"pure", "Flag"},
        {{"off", ""}, {"on", ""}});
    registry.insert_feature_plugin<IndexFeature<Mode, "mode_index">>();
    registry.insert_feature_plugin<IndexFeature<Level, "level_index">>();
    registry.insert_feature_plugin<IndexFeature<Flag, "flag_index">>();
    registry.insert_feature_plugin<LevelDefaultFeature>("cfg");
    registry.insert_feature_plugin<TotalModesFeature>();
    registry.insert_feature_plugin<ValueFeature<9, "fast">>();
    registry.insert_feature_plugin<CombineFeature>();
    return registry;
}

int evaluate_with_enums(const std::string& expression)
{
    const auto parsed = parser::tokenize_and_parse(expression);
    const auto decorated = semantics::decorate(*parsed, make_enum_registry());
    const bytecode::Program program = bytecode::compile(*decorated);
    return bytecode::execute<int>(program);
}

std::string get_enum_error(const std::string& expression)
{
    try {
        evaluate_with_enums(expression);
    } catch (const ContextError& e) {
        return e.what();
    }

    ADD_FAILURE() << "Expected a ContextError for " << expression;
    return "";
}

void expect_enum_error(
    const std::string& expression,
    const std::string& expected)
{
    const std::string message = get_enum_error(expression);
    EXPECT_NE(message.find(expected), std::string::npos) << message;
}

} // namespace

TEST(EnumTests, test_scoped_enumerators)
{
    EXPECT_EQ(evaluate_with_enums("mode_index(Mode::slow)"), 1);
    EXPECT_EQ(evaluate_with_enums("mode_index(::Mode::fast)"), 0);
    EXPECT_EQ(evaluate_with_enums("level_index(cfg::Level::high)"), 1);
    EXPECT_EQ(evaluate_with_enums("level_index(::cfg::Level::slow)"), 2);
    EXPECT_EQ(
        evaluate_with_enums("using namespace cfg in level_index(Level::low)"),
        0);
}

TEST(EnumTests, test_enumerators_are_typed_values)
{
    EXPECT_EQ(evaluate_with_enums("let m := Mode::slow in mode_index(m)"), 1);
    EXPECT_EQ(
        evaluate_with_enums(
            "total_modes([Mode::fast, Mode::slow, Mode::slow])"),
        5);
    EXPECT_EQ(
        evaluate_with_enums(
            "mode_index(if false then Mode::fast else Mode::slow)"),
        1);

    expect_enum_error(
        "mode_index(cfg::Level::low)",
        "Cannot convert from type 'cfg::Level' to type 'Mode'");
    expect_enum_error(
        "[Mode::fast, cfg::Level::low]",
        "List contains elements of different types");
}

TEST(EnumTests, test_bare_enumerators_are_undeclared)
{
    expect_enum_error("mode_index(slow)", "Undeclared symbol 'slow'");
}

TEST(EnumTests, test_using_enum)
{
    EXPECT_EQ(evaluate_with_enums("using enum Mode in mode_index(slow)"), 1);
    EXPECT_EQ(
        evaluate_with_enums("using enum cfg::Level in level_index(high)"),
        1);
    EXPECT_EQ(
        evaluate_with_enums(
            "using enum ::Mode, pure::Flag in "
            "combine(mode_index(slow), flag_index(on))"),
        11);
    EXPECT_EQ(
        evaluate_with_enums(
            "using namespace cfg in using enum Level in level_index(low)"),
        0);
}

TEST(EnumTests, test_using_enum_is_a_block_scope)
{
    // The enumerators hide the features of the enclosing namespaces.
    EXPECT_EQ(evaluate_with_enums("using enum Mode in mode_index(fast)"), 0);
    expect_enum_error("mode_index(fast)", "Cannot convert from type");

    // The innermost declaration wins.
    EXPECT_EQ(
        evaluate_with_enums(
            "using enum Mode in using enum cfg::Level in level_index(slow)"),
        2);
    EXPECT_EQ(
        evaluate_with_enums(
            "using enum Mode in let slow := Mode::fast in mode_index(slow)"),
        0);
    EXPECT_EQ(
        evaluate_with_enums(
            "let fast := Mode::slow in using enum Mode in mode_index(fast)"),
        0);

    // The scope ends with the using-expression.
    expect_enum_error(
        "combine(using enum Mode in mode_index(slow), mode_index(slow))",
        "Undeclared symbol 'slow'");
}

TEST(EnumTests, test_enums_of_one_using_enum_share_a_scope)
{
    expect_enum_error(
        "using enum Mode, cfg::Level in 1",
        "The value 'slow' of the enum 'cfg::Level' is already declared in the "
        "current scope.");
}

TEST(EnumTests, test_default_values_are_looked_up_in_namespace)
{
    EXPECT_EQ(evaluate_with_enums("cfg::level_default()"), 1);
    EXPECT_EQ(
        evaluate_with_enums("using enum Mode in cfg::level_default()"),
        1);
}

TEST(EnumTests, test_undeclared_enums_and_values)
{
    expect_enum_error("Mode::medium", "The enum 'Mode' has no value 'medium'.");
    expect_enum_error("using enum Nope in 1", "Undeclared enum 'Nope'.");
    expect_enum_error("using enum cfg in 1", "Undeclared enum 'cfg'.");
    expect_enum_error(
        "using enum cfg::level_default in 1",
        "Undeclared enum 'cfg::level_default'.");
    expect_enum_error("Mode()", "Undeclared symbol 'Mode'.");
    expect_enum_error(
        "Mode::fast()",
        "The callee of type 'Mode' is not a function.");
    expect_enum_error(
        "using enum Mode in fast()",
        "The callee of type 'Mode' is not a function.");
}

TEST(EnumTests, test_enums_declare_namespaces)
{
    // The namespace pure only contains an enum.
    EXPECT_EQ(
        evaluate_with_enums("using namespace pure in flag_index(Flag::on)"),
        1);
}

TEST(EnumTests, test_invalid_enums_are_registry_errors)
{
    expect_registry_error(
        [](plugins::Registry& registry) {
            registry.insert_enum_information<Mode>({}, {{"fast", ""}});
        },
        "has no name.");

    expect_registry_error(
        [](plugins::Registry& registry) {
            registry.insert_enum_information<Mode>(
                {"let", "Mode"},
                {{"fast", ""}});
        },
        "The name component 'let' of the enum 'let::Mode' is not an "
        "identifier or is a keyword.");

    expect_registry_error(
        [](plugins::Registry& registry) {
            registry.insert_enum_information<Mode>({"Mode"}, {{"if", ""}});
        },
        "The value 'if' of the enum 'Mode' is not an identifier or is a "
        "keyword.");

    expect_registry_error(
        [](plugins::Registry& registry) {
            registry.insert_enum_information<Mode>(
                {"Mode"},
                {{"fast", ""}, {"fast", ""}});
        },
        "The value 'fast' of the enum 'Mode' is defined multiple times.");

    expect_registry_error(
        [](plugins::Registry& registry) {
            registry.insert_enum_information<Mode>({"E"}, {{"fast", ""}});
            registry.insert_enum_information<Flag>({"E"}, {{"on", ""}});
        },
        "Multiple enums are named 'E'.");

    expect_registry_error(
        [](plugins::Registry& registry) {
            registry.insert_feature_plugin<CombineFeature>();
            registry.insert_enum_information<Mode>({"combine"}, {{"fast", ""}});
        },
        "The enum 'combine' has the same name as a feature.");

    expect_registry_error(
        [](plugins::Registry& registry) {
            registry.insert_feature_plugin<CombineFeature>();
            registry.insert_enum_information<Mode>(
                {"combine", "Mode"},
                {{"fast", ""}});
        },
        "The namespace 'combine' has the same name as a feature.");

    expect_registry_error(
        [](plugins::Registry& registry) {
            registry.insert_enum_information<Mode>({"Mode"}, {{"fast", ""}});
            registry.insert_feature_plugin<ValueFeature<1, "value">>("Mode");
        },
        "The namespace 'Mode' has the same name as an enum.");
}

namespace {

// Decorates the expression with the enum registry, without compiling it.
void decorate_with_enums(const std::string& expression)
{
    const auto parsed = parser::tokenize_and_parse(expression);
    semantics::decorate(*parsed, make_enum_registry());
}

// The message of the ContextError thrown by the decoration.
std::string get_decoration_error(const std::string& expression)
{
    try {
        decorate_with_enums(expression);
    } catch (const ContextError& e) {
        return e.what();
    }

    ADD_FAILURE() << "Expected a ContextError for " << expression;
    return "";
}

void expect_decoration_error(
    const std::string& expression,
    const std::string& expected)
{
    const std::string message = get_decoration_error(expression);
    EXPECT_NE(message.find(expected), std::string::npos) << message;
}

void expect_decorated(const std::string& expression)
{
    try {
        decorate_with_enums(expression);
    } catch (const ContextError& e) {
        ADD_FAILURE() << "Unexpected error for " << expression << ":\n"
                      << e.what();
    }
}

} // namespace

TEST(LambdaTests, test_lambdas_are_decorated)
{
    expect_decorated("fun(x : int) -> int: x");
    expect_decorated("fun() -> Mode: Mode::fast");
    expect_decorated(
        "let f := fun(x : int, y : int) -> int: combine(x, y) in "
        "f(1, 2)");
}

TEST(LambdaTests, test_lambda_type_name)
{
    expect_decoration_error(
        "combine(fun(x : int, l : cfg::Level) -> bool: true)",
        "Cannot convert from type 'fun(int, cfg::Level) -> bool' to type "
        "'int'");
}

TEST(LambdaTests, test_types_are_looked_up_like_identifiers)
{
    expect_decorated("fun(b : bool, d : double, s : string) -> string: s");
    expect_decorated("fun(l : cfg::Level) -> int: level_index(l)");
    expect_decorated("fun(l : ::cfg::Level) -> int: level_index(l)");
    expect_decorated("using namespace cfg in fun(l : Level) -> Level: l");

    expect_decoration_error(
        "fun(l : Level) -> int: 1",
        "Undeclared type 'Level'.");
    expect_decoration_error(
        "fun(x : int) -> nothing: 1",
        "Undeclared type 'nothing'.");
    expect_decoration_error(
        "fun(x : a::T) -> int: 1",
        "Undeclared namespace or enum 'a'.");
    // A feature is not a type.
    expect_decoration_error(
        "fun(x : combine) -> int: 1",
        "Undeclared type 'combine'.");
}

TEST(LambdaTests, test_return_type_is_type_of_body_if_left_out)
{
    expect_decoration_error(
        "combine(fun(x : int, l : cfg::Level): l)",
        "Cannot convert from type 'fun(int, cfg::Level) -> cfg::Level' to "
        "type 'int'");
    expect_decoration_error(
        "combine(fun(): fun(x : int): x)",
        "Cannot convert from type 'fun() -> fun(int) -> int' to type 'int'");
}

TEST(LambdaTests, test_duplicate_parameter_names)
{
    expect_decoration_error(
        "fun(x : int, y : int, x : bool) -> int: 1",
        "The lambda has several parameters named 'x'.");
}

TEST(LambdaTests, test_body_must_convert_into_return_type)
{
    expect_decoration_error(
        "fun(x : int) -> bool: x",
        "Cannot convert from type 'int' to type 'bool'");
}

TEST(LambdaTests, test_lambdas_have_no_captures)
{
    expect_decoration_error(
        "let y := 1 in fun(x : int) -> int: y",
        "The variable 'y' of an enclosing scope cannot be used in the body "
        "of a lambda, because lambdas have no captures.");

    // Not even the parameters of an enclosing lambda.
    expect_decoration_error(
        "fun(x : int) -> int: let g := fun(y : int) -> int: x in 1",
        "The variable 'x' of an enclosing scope cannot be used");

    // A variable of the enclosing scope still hides a feature.
    expect_decoration_error(
        "let fast := 1 in fun() -> int: fast()",
        "The variable 'fast' of an enclosing scope cannot be used");
}

TEST(LambdaTests, test_lambda_bodies_can_use_names_that_are_not_variables)
{
    // Parameters and the variables of the body.
    expect_decorated("let x := true in fun(x : int) -> int: x");
    expect_decorated("fun(x : int) -> int: let y := x in combine(y, x)");

    // Features, enumerators and using-expressions of the context.
    expect_decorated("fun() -> int: fast()");
    expect_decorated("using enum Mode in fun() -> int: mode_index(slow)");
    expect_decorated("using namespace cfg in fun() -> int: level_default()");

    // The default values are decorated as outside of the lambda.
    expect_decorated("let x := 1 in fun() -> int: cfg::level_default()");
}

TEST(LambdaTests, test_calls_of_lambdas)
{
    const std::string f =
        "let f := fun(x : int, y : int) -> int: combine(x, y) in ";
    expect_decorated(f + "f(1, 2)");
    expect_decorated(f + "let g := f in g(1, 2)");

    expect_decoration_error(
        f + "f(1)",
        "A lambda of type 'fun(int, int) -> int' expects 2 arguments, but 1 "
        "were given.");
    expect_decoration_error(
        f + "f(x=1, y=2)",
        "A lambda of type 'fun(int, int) -> int' cannot be called with "
        "keyword arguments, but the keyword arguments");
    expect_decoration_error(
        f + "f(1, true)",
        "Cannot convert from type 'bool' to type 'int'");
}

TEST(LambdaTests, test_lambdas_are_only_called_by_the_name_of_a_variable)
{
    expect_decoration_error(
        "let f := fun() -> int: 1 in (f)()",
        "A lambda of type 'fun() -> int' can only be called by the name of a "
        "variable.");
    expect_decoration_error(
        "(fun() -> int: 1)()",
        "A lambda of type 'fun() -> int' can only be called by the name of a "
        "variable.");
}

TEST(LambdaTests, test_every_lambda_has_its_own_type)
{
    expect_decorated(
        "let f := fun() -> int: 1 in let g := if true then f else f in g()");
    expect_decoration_error(
        "let f := fun() -> int: 1, g := fun() -> int: 1 in "
        "if true then f else g",
        "The branches of the conditional have the incompatible types "
        "'fun() -> int' and 'fun() -> int'.");
}

namespace {

struct Token {
    int value;
};

// Converts into a Token, as a shared_ptr to a derived class does.
struct SpecialToken : Token {};

constexpr auto make_token = [](int value) {
    return std::make_shared<Token>(value);
};

class TokenFeature
    : public bindings::FunctionFeature<std::shared_ptr<Token>, make_token> {
public:
    TokenFeature()
        : FunctionFeature("token", bindings::Argument("value"))
    {
    }
};

constexpr auto make_special_token = [](int value) {
    return std::make_shared<SpecialToken>(Token{value});
};

class SpecialTokenFeature
    : public bindings::
          FunctionFeature<std::shared_ptr<SpecialToken>, make_special_token> {
public:
    SpecialTokenFeature()
        : FunctionFeature("special", bindings::Argument("value"))
    {
    }
};

constexpr auto token_value = [](std::shared_ptr<Token> token) {
    return token->value;
};

class TokenValueFeature : public bindings::FunctionFeature<int, token_value> {
public:
    TokenValueFeature()
        : FunctionFeature("value", bindings::Argument("token"))
    {
    }
};

// The number of shared_ptrs that hold the token, which tells whether the
// token was copied or moved into the argument.
constexpr auto token_uses = [](std::shared_ptr<Token> token) {
    return static_cast<int>(token.use_count());
};

class TokenUsesFeature : public bindings::FunctionFeature<int, token_uses> {
public:
    TokenUsesFeature()
        : FunctionFeature("uses", bindings::Argument("token"))
    {
    }
};

plugins::Registry make_lambda_registry()
{
    plugins::Registry registry;
    registry.insert_type_information<Token>("Token");
    registry.insert_type_information<SpecialToken>("SpecialToken");
    registry.insert_conversion<
        std::shared_ptr<SpecialToken>,
        std::shared_ptr<Token>>();
    registry.insert_feature_plugin<CombineFeature>();
    registry.insert_feature_plugin<TokenFeature>();
    registry.insert_feature_plugin<SpecialTokenFeature>();
    registry.insert_feature_plugin<TokenValueFeature>();
    registry.insert_feature_plugin<TokenUsesFeature>();
    return registry;
}

int evaluate_lambdas(const std::string& expression)
{
    const auto parsed = parser::tokenize_and_parse(expression);
    const auto decorated = semantics::decorate(*parsed, make_lambda_registry());
    const bytecode::Program program = bytecode::compile(*decorated);
    return bytecode::execute<int>(program);
}

} // namespace

TEST(LambdaTests, test_call_of_lambda)
{
    EXPECT_EQ(
        evaluate_lambdas(
            "let f := fun(x : int, y : int) -> int: combine(x, y) in f(1, 2)"),
        12);
    EXPECT_EQ(evaluate_lambdas("let f := fun() -> int: 7 in f()"), 7);
}

TEST(LambdaTests, test_lambda_is_called_several_times)
{
    EXPECT_EQ(
        evaluate_lambdas(
            "let f := fun(x : int) -> int: combine(x, x) in "
            "combine(f(1), f(2))"),
        132);
}

TEST(LambdaTests, test_nested_calls)
{
    // A lambda called in the body of a lambda.
    EXPECT_EQ(
        evaluate_lambdas(
            "let f := fun(x : int) -> int: "
            "let g := fun(y : int) -> int: combine(y, 1) in g(g(x)) in f(2)"),
        211);

    // The call of a lambda as argument of a call of a lambda.
    EXPECT_EQ(
        evaluate_lambdas(
            "let f := fun(x : int) -> int: combine(x, 0), "
            "g := fun(y : int) -> int: combine(y, 5) in g(f(3))"),
        305);
}

TEST(LambdaTests, test_call_does_not_overwrite_values_of_caller)
{
    EXPECT_EQ(
        evaluate_lambdas(
            "let t := token(9), f := fun(x : int) -> int: x in "
            "combine(f(1), value(t))"),
        19);
}

TEST(LambdaTests, test_conditionals_and_lambdas)
{
    EXPECT_EQ(
        evaluate_lambdas(
            "let f := fun(b : bool) -> int: if b then 1 else 2 in "
            "combine(f(true), f(false))"),
        12);
    EXPECT_EQ(
        evaluate_lambdas(
            "let f := fun(x : int) -> int: combine(x, x) in "
            "if false then 0 else f(3)"),
        33);
}

TEST(LambdaTests, test_arguments_are_moved_on_last_use)
{
    EXPECT_EQ(evaluate_lambdas("uses(token(1))"), 1);

    // The argument and the parameter are moved.
    EXPECT_EQ(
        evaluate_lambdas(
            "let f := fun(t : Token) -> int: uses(t) in f(token(1))"),
        1);
    EXPECT_EQ(
        evaluate_lambdas(
            "let t := token(1), "
            "f := fun(t : Token) -> int: uses(t) in f(t)"),
        1);

    /*
      The uses before the last one copy the variable. The arguments of a call
      of a lambda are constructed in the order in which they are written.
    */
    EXPECT_EQ(
        evaluate_lambdas(
            "let t := token(1), "
            "f := fun(t : Token) -> int: uses(t), "
            "g := fun(a : int, b : int) -> int: combine(a, b) in "
            "g(f(t), uses(t))"),
        21);
    EXPECT_EQ(
        evaluate_lambdas(
            "let f := fun(t : Token) -> int: "
            "let g := fun(a : int, b : int) -> int: combine(a, b) "
            "in g(uses(t), uses(t)) in f(token(1))"),
        21);
}

/*
  The arguments of a feature are constructed in the order in which they are
  written, so the last use of a variable is the last one written.
*/
TEST(LambdaTests, test_arguments_of_features_are_constructed_in_order)
{
    EXPECT_EQ(
        evaluate_lambdas("let t := token(1) in combine(uses(t), uses(t))"),
        21);
    EXPECT_EQ(
        evaluate_lambdas("let t := token(1) in combine(uses(t), b=uses(t))"),
        21);
    EXPECT_EQ(
        evaluate_lambdas("let t := token(1) in combine(b=uses(t), a=uses(t))"),
        12);
    EXPECT_EQ(
        evaluate_lambdas("let t := token(1) in combine(a=uses(t), b=uses(t))"),
        21);
}

TEST(LambdaTests, test_arguments_and_results_are_converted)
{
    EXPECT_EQ(
        evaluate_lambdas(
            "let f := fun(t : Token) -> int: value(t) in f(special(5))"),
        5);
    EXPECT_EQ(
        evaluate_lambdas(
            "let f := fun(x : int) -> Token: special(x) in value(f(4))"),
        4);
}

TEST(LambdaTests, test_calls_of_lambdas_without_return_type)
{
    EXPECT_EQ(
        evaluate_lambdas("let f := fun(x : int): combine(x, 1) in f(2)"),
        21);
    EXPECT_EQ(
        evaluate_lambdas("let f := fun(x : int): special(x) in value(f(4))"),
        4);

    // A lambda that returns a lambda.
    EXPECT_EQ(
        evaluate_lambdas(
            "let f := fun(): fun(x : int): combine(x, 2) in "
            "let g := f() in g(3)"),
        32);
}

TEST(LambdaTests, test_error_in_body_is_reported_with_call)
{
    try {
        evaluate_lambdas(
            "let f := fun(x : int) -> int: combine(x, 1) in f(-1)");
        FAIL() << "Expected a ContextError.";
    } catch (const ContextError& e) {
        const std::string message = e.what();
        const std::size_t call = message.find("Calling lambda");
        const std::size_t body =
            message.find("Executing the body of the lambda");
        const std::size_t error = message.find("a must not be negative");
        ASSERT_NE(call, std::string::npos) << message;
        ASSERT_NE(body, std::string::npos) << message;
        ASSERT_NE(error, std::string::npos) << message;
        EXPECT_LT(call, body) << message;
        EXPECT_LT(body, error) << message;
    }
}

namespace {

constexpr auto milliseconds = [](int value) { return value; };

// _ms(value) returns the number of milliseconds.
class MillisecondsSuffix : public bindings::FunctionFeature<int, milliseconds> {
public:
    MillisecondsSuffix()
        : FunctionFeature("_ms", bindings::Argument("value"))
    {
    }
};

constexpr auto seconds = [](double value) {
    return static_cast<int>(value * 1000);
};

// _s(value) returns the number of milliseconds of the seconds.
class SecondsSuffix : public bindings::FunctionFeature<int, seconds> {
public:
    SecondsSuffix()
        : FunctionFeature("_s", bindings::Argument("value"))
    {
    }
};

plugins::Registry make_suffix_registry()
{
    plugins::Registry registry;
    plugins::add_number_suffixes(registry);
    registry.insert_literal_suffix_plugin<MillisecondsSuffix>("units");
    registry.insert_literal_suffix_plugin<SecondsSuffix>("units");
    registry.insert_feature_plugin<CombineFeature>();
    return registry;
}

int evaluate_with_suffixes(const std::string& expression)
{
    const auto parsed = parser::tokenize_and_parse(expression);
    const auto decorated = semantics::decorate(*parsed, make_suffix_registry());
    const bytecode::Program program = bytecode::compile(*decorated);
    return bytecode::execute<int>(program);
}

void expect_suffix_error(
    const std::string& expression,
    const std::string& expected)
{
    try {
        evaluate_with_suffixes(expression);
        ADD_FAILURE() << "Expected a ContextError for " << expression;
    } catch (const ContextError& e) {
        EXPECT_NE(std::string(e.what()).find(expected), std::string::npos)
            << e.what();
    }
}

std::string print_with_suffixes(const std::string& expression)
{
    const auto parsed = parser::tokenize_and_parse(expression);
    const auto decorated = semantics::decorate(*parsed, make_suffix_registry());
    std::ostringstream out;
    decorated->print(out, 0);
    return out.str();
}

} // namespace

TEST(LiteralSuffixTests, test_number_suffixes)
{
    EXPECT_EQ(evaluate_with_suffixes("10_k"), 10000);
    EXPECT_EQ(evaluate_with_suffixes("10_K"), 10000);
    EXPECT_EQ(evaluate_with_suffixes("2_m"), 2'000'000);
    EXPECT_EQ(evaluate_with_suffixes("2_M"), 2'000'000);
    EXPECT_EQ(evaluate_with_suffixes("1_g"), 1'000'000'000);
    EXPECT_EQ(evaluate_with_suffixes("1_G"), 1'000'000'000);
    EXPECT_EQ(evaluate_with_suffixes("-3_k"), -3000);
    EXPECT_EQ(evaluate_with_suffixes("combine(1_k, 2)"), 10002);
}

TEST(LiteralSuffixTests, test_number_suffix_overflow)
{
    expect_suffix_error(
        "3_g",
        "The value 3 multiplied by 1000000000 is too large for an int.");
    expect_suffix_error("3_g", "Applying literal suffix '_g'");
}

TEST(LiteralSuffixTests, test_suffixes_are_looked_up_like_features)
{
    expect_suffix_error("10_ms", "Undeclared literal suffix '_ms'.");
    EXPECT_EQ(evaluate_with_suffixes("using namespace units in 10_ms"), 10);
    expect_suffix_error("10_x", "Undeclared literal suffix '_x'.");
}

TEST(LiteralSuffixTests, test_variables_do_not_hide_suffixes)
{
    EXPECT_EQ(evaluate_with_suffixes("let _k := 5 in combine(2_k, _k)"), 20005);
}

TEST(LiteralSuffixTests, test_suffixes_cannot_be_called)
{
    expect_suffix_error("_k(10)", "Undeclared symbol '_k'.");
    expect_suffix_error("units::_ms(10)", "Undeclared symbol 'units::_ms'.");
    expect_suffix_error("_k", "Undeclared symbol '_k'.");
}

TEST(LiteralSuffixTests, test_suffix_with_double_parameter)
{
    EXPECT_EQ(evaluate_with_suffixes("using namespace units in 1.5_s"), 1500);
    // An integer is passed as a double.
    EXPECT_EQ(evaluate_with_suffixes("using namespace units in 2_s"), 2000);
    // A float is not passed as an int.
    expect_suffix_error(
        "1.5_k",
        "The literal suffix '_k' takes an int, so it cannot be applied to the "
        "float '1.5'.");
}

TEST(LiteralSuffixTests, test_printed_suffixes)
{
    EXPECT_EQ(print_with_suffixes("10_k"), "10_k");
    // The suffix _s only takes a double, so the int is read as a double.
    EXPECT_EQ(print_with_suffixes("using namespace units in 2_s"), "2.0_s");
}

namespace {

constexpr auto add = [](int a, int b) { return a + b; };

class TwoParameterSuffix : public bindings::FunctionFeature<int, add> {
public:
    TwoParameterSuffix()
        : FunctionFeature(
              "_two",
              bindings::Argument("a"),
              bindings::Argument("b"))
    {
    }
};

constexpr auto length = [](std::string value) {
    return static_cast<int>(value.size());
};

class StringSuffix : public bindings::FunctionFeature<int, length> {
public:
    StringSuffix()
        : FunctionFeature("_len", bindings::Argument("value"))
    {
    }
};

class NoUnderscoreSuffix : public bindings::FunctionFeature<int, milliseconds> {
public:
    NoUnderscoreSuffix()
        : FunctionFeature("ms", bindings::Argument("value"))
    {
    }
};

} // namespace

TEST(LiteralSuffixTests, test_invalid_suffixes_are_registry_errors)
{
    expect_registry_error(
        [](plugins::Registry& registry) {
            registry.insert_literal_suffix_plugin<NoUnderscoreSuffix>();
        },
        "The literal suffix 'ms' does not start with '_' or is not an "
        "identifier.");

    expect_registry_error(
        [](plugins::Registry& registry) {
            registry.insert_literal_suffix_plugin<TwoParameterSuffix>();
        },
        "The literal suffix '_two' must have exactly one parameter, of type "
        "int or double.");

    expect_registry_error(
        [](plugins::Registry& registry) {
            registry.insert_literal_suffix_plugin<StringSuffix>();
        },
        "The literal suffix '_len' must have exactly one parameter, of type "
        "int or double.");

    expect_registry_error(
        [](plugins::Registry& registry) {
            registry.insert_literal_suffix_plugin<MillisecondsSuffix>("units");
            registry.insert_literal_suffix_plugin<MillisecondsSuffix>("units");
        },
        "Multiple literal suffixes with a parameter of type int are defined "
        "for the key 'units::_ms'.");
}

namespace {

constexpr auto duration_seconds = [](std::chrono::duration<double> duration) {
    return duration.count();
};

// wait(duration) returns the duration in seconds, as a time limit reads it.
class WaitFeature : public bindings::FunctionFeature<double, duration_seconds> {
public:
    WaitFeature()
        : FunctionFeature("wait", bindings::Argument("duration"))
    {
    }
};

double evaluate_durations(const std::string& expression)
{
    plugins::Registry registry;
    plugins::add_time_suffixes(registry);
    registry.insert_feature_plugin<WaitFeature>();

    const auto parsed = parser::tokenize_and_parse(expression);
    const auto decorated = semantics::decorate(*parsed, registry);
    const bytecode::Program program = bytecode::compile(*decorated);
    return bytecode::execute<double>(program);
}

} // namespace

TEST(LiteralSuffixTests, test_time_suffixes_give_seconds)
{
    EXPECT_DOUBLE_EQ(evaluate_durations("10_ms"), 0.01);
    EXPECT_DOUBLE_EQ(evaluate_durations("1.5_s"), 1.5);
    EXPECT_DOUBLE_EQ(evaluate_durations("2_min"), 120);
    EXPECT_DOUBLE_EQ(evaluate_durations("0.5_h"), 1800);
}

TEST(LiteralSuffixTests, test_time_suffixes_as_durations)
{
    EXPECT_DOUBLE_EQ(evaluate_durations("wait(2_min)"), 120);
    EXPECT_DOUBLE_EQ(evaluate_durations("wait(250_ms)"), 0.25);
}

TEST(LiteralSuffixTests, test_signs_of_doubles)
{
    EXPECT_DOUBLE_EQ(evaluate_durations("-1.5"), -1.5);
    EXPECT_DOUBLE_EQ(evaluate_durations("+2.5"), 2.5);
    EXPECT_DOUBLE_EQ(evaluate_durations("-1_h"), -3600);
    EXPECT_DOUBLE_EQ(evaluate_durations("wait(-250_ms)"), -0.25);
    EXPECT_DOUBLE_EQ(evaluate_durations("- -1.5"), 1.5);
}

TEST(LiteralSuffixTests, test_signs_apply_to_numbers_only)
{
    const std::string message = get_error("-true");
    EXPECT_NE(
        message.find(
            "The operand of '-' has the type 'bool', but must have "
            "the type int or double."),
        std::string::npos)
        << message;
}

TEST(LiteralSuffixTests, test_digit_separators_have_no_meaning)
{
    EXPECT_EQ(evaluate_with_suffixes("1'000"), 1000);
    EXPECT_EQ(evaluate_with_suffixes("-2'147'483'646"), -2'147'483'646);
    EXPECT_EQ(evaluate_with_suffixes("1'5_k"), 15000);
    EXPECT_EQ(
        evaluate_with_suffixes("using namespace units in 1'500_ms"),
        1500);
    EXPECT_EQ(
        evaluate_with_suffixes("using namespace units in 1'500_s"),
        1'500'000);
    expect_suffix_error(
        "2'147'483'647",
        "Absolute value of integer constant too large: '2'147'483'647'");
}

TEST(LiteralSuffixTests, test_digit_separators_are_not_printed)
{
    EXPECT_EQ(print_with_suffixes("1'000"), "1000");
    EXPECT_EQ(print_with_suffixes("1'0_k"), "10_k");
}

TEST(PrintTests, test_literals_are_printed_by_their_values)
{
    EXPECT_EQ(print_with_suffixes("infinity"), "infinity");
    EXPECT_EQ(print_with_suffixes("-infinity"), "-infinity");
    EXPECT_EQ(print_with_suffixes("2.50"), "2.5");
    EXPECT_EQ(print_with_suffixes("1."), "1.0");
    EXPECT_EQ(print_with_suffixes(".5"), "0.5");
    EXPECT_EQ(print_with_suffixes("1e3"), "1000.0");
    EXPECT_EQ(print_with_suffixes("1e20"), "1e+20");
    EXPECT_EQ(print_with_suffixes("1.5e-7"), "1.5e-07");
    EXPECT_EQ(
        print_with_suffixes("convert<double>(infinity)"),
        "convert<double>(infinity)");
    EXPECT_EQ(print_with_suffixes(R"("a\"b\\c\nd")"), R"("a\"b\\c\nd")");
}

TEST(PrintTests, test_printed_literals_are_read_back)
{
    for (const std::string expression :
         {"1.5e-7", "1e20", "0.1 + 0.2", "2.0_s", R"("a\"b\\c\nd")"}) {
        const std::string printed = print_with_suffixes(
            std::format("using namespace units in {}", expression));
        EXPECT_EQ(
            print_with_suffixes(
                std::format("using namespace units in {}", printed)),
            printed);
    }
}

namespace {

constexpr auto milliseconds_of_seconds = [](double value) {
    return static_cast<int>(value * 1000);
};

// _ms(value) for floats returns the value multiplied by 1000.
class FloatMillisecondsSuffix
    : public bindings::FunctionFeature<int, milliseconds_of_seconds> {
public:
    FloatMillisecondsSuffix()
        : FunctionFeature("_ms", bindings::Argument("value"))
    {
    }
};

int evaluate_overloads(const std::string& expression)
{
    plugins::Registry registry;
    registry.insert_literal_suffix_plugin<MillisecondsSuffix>();
    registry.insert_literal_suffix_plugin<FloatMillisecondsSuffix>();

    const auto parsed = parser::tokenize_and_parse(expression);
    const auto decorated = semantics::decorate(*parsed, registry);
    const bytecode::Program program = bytecode::compile(*decorated);
    return bytecode::execute<int>(program);
}

} // namespace

TEST(LiteralSuffixTests, test_overloads_by_literal)
{
    // An integer is passed to the overload for integers.
    EXPECT_EQ(evaluate_overloads("2_ms"), 2);
    // A float is passed to the overload for floats.
    EXPECT_EQ(evaluate_overloads("2.0_ms"), 2000);
}

TEST(LiteralSuffixTests, test_duplicate_float_overloads_are_registry_errors)
{
    expect_registry_error(
        [](plugins::Registry& registry) {
            registry.insert_literal_suffix_plugin<FloatMillisecondsSuffix>(
                "units");
            registry.insert_literal_suffix_plugin<FloatMillisecondsSuffix>(
                "units");
        },
        "Multiple literal suffixes with a parameter of type double are "
        "defined for the key 'units::_ms'.");
}

namespace {

using downward::utils::Bytes;
using downward::utils::FBytes;
using downward::utils::Kilobytes;

constexpr auto count_bytes = [](Bytes size) {
    return static_cast<double>(size.count());
};

// bytes(size) returns the number of bytes of the size.
class BytesFeature : public bindings::FunctionFeature<double, count_bytes> {
public:
    BytesFeature()
        : FunctionFeature("bytes", bindings::Argument("size"))
    {
    }
};

constexpr auto count_float_bytes = [](FBytes size) {
    return static_cast<double>(size.count());
};

// float_bytes(size) returns the number of bytes of the size.
class FloatBytesFeature
    : public bindings::FunctionFeature<double, count_float_bytes> {
public:
    FloatBytesFeature()
        : FunctionFeature("float_bytes", bindings::Argument("size"))
    {
    }
};

constexpr auto count_kilobytes = [](Kilobytes size) {
    return static_cast<double>(size.count());
};

// kilobytes(size) returns the number of kilobytes of the size.
class KilobytesFeature
    : public bindings::FunctionFeature<double, count_kilobytes> {
public:
    KilobytesFeature()
        : FunctionFeature("kilobytes", bindings::Argument("size"))
    {
    }
};

plugins::Registry make_byte_registry()
{
    plugins::Registry registry;
    downward::cli::utils::add_byte_literal_suffixes(registry);
    registry.insert_feature_plugin<BytesFeature>();
    registry.insert_feature_plugin<FloatBytesFeature>();
    registry.insert_feature_plugin<KilobytesFeature>();
    return registry;
}

double evaluate_bytes(const std::string& expression)
{
    const auto parsed = parser::tokenize_and_parse(
        std::format(
            "using namespace downward::byte_literals in {}",
            expression));
    const auto decorated = semantics::decorate(*parsed, make_byte_registry());
    const bytecode::Program program = bytecode::compile(*decorated);
    return bytecode::execute<double>(program);
}

std::string get_byte_error(const std::string& expression)
{
    try {
        evaluate_bytes(expression);
    } catch (const std::exception& e) {
        return e.what();
    }
    ADD_FAILURE() << "Expected an error for " << expression;
    return "";
}

} // namespace

TEST(ByteLiteralSuffixTests, test_suffixes_give_their_unit)
{
    EXPECT_DOUBLE_EQ(evaluate_bytes("bytes(10_B)"), 10);
    EXPECT_DOUBLE_EQ(evaluate_bytes("kilobytes(10_KB)"), 10);
    EXPECT_DOUBLE_EQ(evaluate_bytes("float_bytes(1.5_B)"), 1.5);
}

TEST(ByteLiteralSuffixTests, test_lossless_conversions)
{
    EXPECT_DOUBLE_EQ(evaluate_bytes("bytes(10_KB)"), 10000);
    EXPECT_DOUBLE_EQ(evaluate_bytes("bytes(1_KiB)"), 1024);
    EXPECT_DOUBLE_EQ(evaluate_bytes("bytes(1_MiB)"), 1'048'576);
    EXPECT_DOUBLE_EQ(evaluate_bytes("bytes(2_GB)"), 2'000'000'000);
    EXPECT_DOUBLE_EQ(evaluate_bytes("kilobytes(3_MB)"), 3000);
    EXPECT_DOUBLE_EQ(evaluate_bytes("float_bytes(1.5_KB)"), 1500);
    EXPECT_DOUBLE_EQ(evaluate_bytes("float_bytes(2_KiB)"), 2048);
    EXPECT_DOUBLE_EQ(evaluate_bytes("float_bytes(0.5_KiB)"), 512);
}

TEST(ByteLiteralSuffixTests, test_lossy_conversions_are_errors)
{
    // A floating size does not convert into an integer size.
    EXPECT_NE(
        get_byte_error("bytes(1.5_KB)").find("FKilobytes"),
        std::string::npos);
    // Kibibytes are not a multiple of kilobytes.
    EXPECT_NE(
        get_byte_error("kilobytes(1_KiB)").find("Kibibytes"),
        std::string::npos);
    // Bytes are not a multiple of kilobytes.
    EXPECT_NE(
        get_byte_error("kilobytes(1_B)").find("Bytes"),
        std::string::npos);
}

TEST(ArithmeticTests, test_precedence_and_associativity)
{
    EXPECT_EQ(evaluate_with_suffixes("1 + 2 * 3"), 7);
    EXPECT_EQ(evaluate_with_suffixes("(1 + 2) * 3"), 9);
    EXPECT_EQ(evaluate_with_suffixes("10 - 3 - 2"), 5);
    EXPECT_EQ(evaluate_with_suffixes("10 - (3 - 2)"), 9);
    EXPECT_EQ(evaluate_with_suffixes("2 * 3 % 4"), 2);
    EXPECT_EQ(evaluate_with_suffixes("100 / 10 / 5"), 2);
    EXPECT_EQ(evaluate_with_suffixes("-2 * 3"), -6);
    EXPECT_EQ(evaluate_with_suffixes("2 - -3"), 5);
    EXPECT_EQ(evaluate_with_suffixes("-(2 + 3)"), -5);
    EXPECT_EQ(evaluate_with_suffixes("1_k * 2 + 1"), 2001);
    EXPECT_EQ(evaluate_with_suffixes("combine(1 + 1, 2 * 3)"), 26);
}

TEST(ArithmeticTests, test_int_division_as_in_cpp)
{
    EXPECT_EQ(evaluate_with_suffixes("7 / 2"), 3);
    EXPECT_EQ(evaluate_with_suffixes("-7 / 2"), -3);
    EXPECT_EQ(evaluate_with_suffixes("7 % 3"), 1);
    EXPECT_EQ(evaluate_with_suffixes("-7 % 3"), -1);
    EXPECT_EQ(evaluate_with_suffixes("7 % -3"), 1);
}

TEST(ArithmeticTests, test_operators_in_expressions)
{
    EXPECT_EQ(evaluate_with_suffixes("let x := 3 in x * x + 1"), 10);
    EXPECT_EQ(
        evaluate_with_suffixes("let f := fun(x : int): x * 2 in f(3) + 1"),
        7);
    EXPECT_EQ(evaluate_with_suffixes("if true then 1 + 1 else 2 * 3"), 2);
    EXPECT_EQ(evaluate_with_suffixes("(if false then 1 else 2) * 3"), 6);
    // The body of a let-expression extends as far as possible.
    EXPECT_EQ(evaluate_with_suffixes("let x := 1 in x + 2 * 3"), 7);
}

TEST(ArithmeticTests, test_doubles)
{
    EXPECT_DOUBLE_EQ(evaluate_durations("1.5 * 2.0"), 3.0);
    EXPECT_DOUBLE_EQ(evaluate_durations("7.0 / 2.0"), 3.5);
    EXPECT_DOUBLE_EQ(evaluate_durations("0.5 - 1.0"), -0.5);
    EXPECT_EQ(
        evaluate_durations("1.0 / 0.0"),
        std::numeric_limits<double>::infinity());
    EXPECT_DOUBLE_EQ(evaluate_durations("wait(1_min + 30_s)"), 90);
}

TEST(ArithmeticTests, test_ints_are_converted_into_doubles)
{
    EXPECT_DOUBLE_EQ(evaluate_durations("1 + 2.5"), 3.5);
    EXPECT_DOUBLE_EQ(evaluate_durations("2.5 * 2"), 5);
    EXPECT_DOUBLE_EQ(evaluate_durations("7 / 2.0"), 3.5);
    // The int infinity is converted into the double infinity.
    EXPECT_EQ(
        evaluate_durations("infinity + 1.5"),
        std::numeric_limits<double>::infinity());
    // Both operands are ints, so the division truncates.
    EXPECT_DOUBLE_EQ(evaluate_durations("wait(7 / 2)"), 3);
}

TEST(ArithmeticTests, test_type_errors)
{
    expect_suffix_error(
        "1 + true",
        "The right operand of '+' has the type 'bool', but must have the type "
        "int or double.");
    expect_suffix_error(
        "\"a\" * 2",
        "The left operand of '*' has the type 'string', but must have the type "
        "int or double.");
    expect_suffix_error(
        "7 % 2.0",
        "The operands of '%' have the types 'int' and 'double', but must have "
        "the type int.");
}

TEST(ArithmeticTests, test_int_errors)
{
    expect_suffix_error("1 / 0", "Division by zero: 1 / 0");
    expect_suffix_error("1 % 0", "Division by zero: 1 % 0");
    expect_suffix_error("1 / 0", "Applying operator '/'");
    expect_suffix_error(
        "infinity - 1",
        "The operands of '-' must be finite ints: infinity - 1");
    expect_suffix_error(
        "2'147'483'646 + 1",
        "The result of 2147483646 + 1 is outside of the range of the finite "
        "ints.");
    expect_suffix_error(
        "-2'147'483'646 - 2",
        "The result of -2147483646 - 2 is outside of the range of the finite "
        "ints.");
    expect_suffix_error(
        "100'000 * 100'000",
        "The result of 100000 * 100000 is outside of the range of the finite "
        "ints.");
}

TEST(ArithmeticTests, test_printing_parenthesizes_the_operands)
{
    EXPECT_EQ(print_with_suffixes("1+2*3"), "1 + (2 * 3)");
    EXPECT_EQ(print_with_suffixes("(1 + 2) * 3"), "(1 + 2) * 3");
    EXPECT_EQ(print_with_suffixes("(1 - 2) - 3"), "(1 - 2) - 3");
    EXPECT_EQ(print_with_suffixes("1 - (2 - 3)"), "1 - (2 - 3)");
    EXPECT_EQ(print_with_suffixes("-(1 + 2)"), "-(1 + 2)");
    EXPECT_EQ(print_with_suffixes("-1 * 2"), "(-1) * 2");
    EXPECT_EQ(print_with_suffixes("1 + 2.5"), "convert<double>(1) + 2.5");
    EXPECT_EQ(
        print_with_suffixes("(if true then 1 else 2) + 3"),
        "(if true then 1 else 2) + 3");
}

TEST(PrintTests, test_implicit_conversions_are_printed)
{
    EXPECT_EQ(print_with_suffixes("[1, 2.5]"), "[convert<double>(1), 2.5]");
    EXPECT_EQ(
        print_with_suffixes("if true then [1] else [2.5]"),
        "if true then convert<list of double>([1]) else [2.5]");
    EXPECT_EQ(
        print_with_suffixes("if true then [] else [1]"),
        "if true then convert<list of int>([]) else [1]");
}

TEST(ConvertTests, test_explicit_conversion)
{
    const auto parsed = parser::tokenize_and_parse("convert<double>(3) / 2");
    const auto decorated = semantics::decorate(*parsed, make_suffix_registry());
    EXPECT_EQ(bytecode::execute<double>(bytecode::compile(*decorated)), 1.5);
}

TEST(ConvertTests, test_conversion_into_the_same_type_does_nothing)
{
    EXPECT_EQ(evaluate_with_suffixes("convert<int>(1) + 2"), 3);
    EXPECT_EQ(print_with_suffixes("convert<int>(1) + 2"), "1 + 2");
}

TEST(ConvertTests, test_printed_conversion_is_read_back)
{
    const std::string printed = print_with_suffixes("1 + 2.5");
    EXPECT_EQ(print_with_suffixes(printed), printed);
}

TEST(ConvertTests, test_invalid_conversions)
{
    expect_suffix_error(
        "convert<bool>(1)",
        "Cannot convert from type 'int' to type 'bool'");
    expect_suffix_error("convert<int>(2.5)", "Cannot convert from type");
    expect_suffix_error("convert<unknown>(1)", "unknown");
}

TEST(ArithmeticTests, test_negated_infinity)
{
    EXPECT_EQ(
        evaluate_with_suffixes("-infinity"),
        std::numeric_limits<int>::min());
    EXPECT_EQ(
        evaluate_with_suffixes("-(-infinity)"),
        std::numeric_limits<int>::max());
    EXPECT_EQ(
        evaluate_durations("-infinity + 1.5"),
        -std::numeric_limits<double>::infinity());
    expect_suffix_error(
        "-infinity + 1",
        "The operands of '+' must be finite ints: -infinity + 1");
    // The negation of the largest finite int stays finite.
    EXPECT_EQ(evaluate_with_suffixes("-2'147'483'646"), -2'147'483'646);
}
