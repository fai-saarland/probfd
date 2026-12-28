#include <gtest/gtest.h>

#include "language/bytecode/emitter.h"
#include "language/bytecode/program.h"
#include "language/bytecode/virtual_machine.h"

#include "language/semantics/conversion.h"
#include "language/semantics/declaration.h"
#include "language/semantics/decorated_expression.h"

#include "language/context.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/semantics/type_registry.h"
#include "language/semantics/types.h"

#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <variant>
#include <vector>

using namespace language;
using namespace language::bindings;
using namespace language::bytecode;

namespace {

// Encodes the parameters as the digits of the result, a missing value as 9.
constexpr auto encode =
    [](std::tuple<int, int> t, std::optional<int> c, int d) {
        return std::get<0>(t) * 1000 + std::get<1>(t) * 100 +
               c.value_or(9) * 10 + d;
    };

class EncodeFeature : public bindings::FunctionFeature<int, encode> {
public:
    EncodeFeature()
        : FunctionFeature(
              "encode",
              bindings::join_arguments(
                  bindings::Argument("a"),
                  bindings::Argument("b")),
              bindings::Argument("c"),
              bindings::Argument("d"))
    {
    }
};

constexpr auto fail = [](int) -> int { throw std::invalid_argument("failed"); };

class FailFeature : public bindings::FunctionFeature<int, fail> {
public:
    FailFeature()
        : FunctionFeature("fail", bindings::Argument("x"))
    {
    }
};

struct alignas(64) Aligned {
    int value;
};

template <typename T>
const semantics::Type& get_type()
{
    return semantics::TypeRegistry::instance()->get_type<T>();
}

template <typename T>
semantics::VariableDefinition make_variable(std::string name)
{
    return semantics::VariableDefinition(
        std::move(name),
        nullptr,
        get_type<T>());
}

} // namespace

TEST(BytecodeTests, test_constant)
{
    Emitter emitter;
    emitter.emit_constant(42);

    EXPECT_EQ(execute<int>(emitter.release_program()), 42);
}

TEST(BytecodeTests, test_negate)
{
    Emitter emitter;
    emitter.emit_constant(42);
    emitter.emit_negate(NumberType::INT);

    EXPECT_EQ(execute<int>(emitter.release_program()), -42);
}

TEST(BytecodeTests, test_negate_double)
{
    Emitter emitter;
    emitter.emit_constant(2.5);
    emitter.emit_negate(NumberType::DOUBLE);

    EXPECT_EQ(execute<double>(emitter.release_program()), -2.5);
}

TEST(BytecodeTests, test_list_keeps_order)
{
    Emitter emitter;
    emitter.emit_constant(1);
    emitter.emit_make_list(1, get_type<std::vector<int>>());
    emitter.emit_constant(2);
    emitter.emit_constant(3);
    emitter.emit_make_list(2, get_type<std::vector<int>>());
    emitter.emit_make_list(2, get_type<std::vector<std::vector<int>>>());

    EXPECT_EQ(
        execute<std::vector<std::vector<int>>>(emitter.release_program()),
        (std::vector<std::vector<int>>{{1}, {2, 3}}));
}

TEST(BytecodeTests, test_empty_list)
{
    Emitter emitter;
    emitter.emit_make_list(0, semantics::TypeRegistry::EMPTY_LIST_TYPE);
    emitter.emit_convert(*semantics::Conversion::resolve(
        semantics::TypeRegistry::EMPTY_LIST_TYPE,
        get_type<std::vector<int>>()));

    EXPECT_TRUE(execute<std::vector<int>>(emitter.release_program()).empty());
}

TEST(BytecodeTests, test_last_use_of_variable_moves_value)
{
    const auto value = std::make_shared<int>(7);
    const semantics::VariableDefinition variable =
        make_variable<std::shared_ptr<int>>("x");

    Emitter emitter;
    emitter.emit_constant(value);
    emitter.define_local(variable, 2);
    emitter.emit_load_local(variable);
    emitter.emit_load_local(variable);
    emitter.emit_make_list(2, get_type<std::vector<std::shared_ptr<int>>>());
    emitter.emit_end_local(variable);

    const Program program = emitter.release_program();
    const auto list = execute<std::vector<std::shared_ptr<int>>>(program);

    ASSERT_EQ(list.size(), 2);
    EXPECT_EQ(list[0], value);
    EXPECT_EQ(list[1], value);

    // This test, the constant of the program and the two list elements hold
    // the value: the first use copied it, the last use moved it.
    EXPECT_EQ(value.use_count(), 4);
}

TEST(BytecodeTests, test_variable_is_destroyed_at_end_of_scope)
{
    const semantics::VariableDefinition variable =
        make_variable<std::shared_ptr<int>>("x");

    Emitter emitter;
    emitter.emit_constant(std::make_shared<int>(7));
    emitter.define_local(variable, 1);
    emitter.emit_load_local(variable);
    emitter.emit_end_local(variable);

    const Program program = emitter.release_program();

    // The last use moves the value. The moved-from value of the variable is
    // only destroyed at the end of its scope.
    ASSERT_EQ(program.instructions.size(), 3);
    EXPECT_TRUE(std::holds_alternative<Move>(program.instructions[1]));
    ASSERT_TRUE(std::holds_alternative<Destroy>(program.instructions[2]));
    EXPECT_EQ(std::get<Destroy>(program.instructions[2]).value.offset, 0);
    EXPECT_EQ(*execute<std::shared_ptr<int>>(program), 7);
}

TEST(BytecodeTests, test_unused_variable_is_destroyed)
{
    const auto value = std::make_shared<int>(7);
    const semantics::VariableDefinition variable =
        make_variable<std::shared_ptr<int>>("x");

    Emitter emitter;
    emitter.emit_constant(value);
    emitter.define_local(variable, 0);
    emitter.emit_constant(1);
    emitter.emit_end_local(variable);

    const Program program = emitter.release_program();
    EXPECT_EQ(execute<int>(program), 1);
    EXPECT_EQ(value.use_count(), 2);
}

TEST(BytecodeTests, test_values_are_aligned)
{
    Emitter emitter;
    emitter.emit_constant(true);
    emitter.emit_constant(Aligned{3});

    // The bool is consumed by the conditional, which selects the aligned value.
    const Program program = [&] {
        const semantics::VariableDefinition variable =
            make_variable<Aligned>("a");
        emitter.define_local(variable, 1);
        emitter.emit_conditional(
            get_type<Aligned>(),
            {{&variable, 1}},
            {},
            [&] { emitter.emit_load_local(variable); },
            [&] { emitter.emit_constant(Aligned{4}); });
        emitter.emit_end_local(variable);
        return emitter.release_program();
    }();

    EXPECT_EQ(program.buffer_alignment, 64);
    EXPECT_EQ(program.result.offset % 64, 0);
    EXPECT_EQ(execute<Aligned>(program).value, 3);
}

TEST(BytecodeTests, test_convert_int_to_double)
{
    const semantics::ConversionFunction int_to_double =
        semantics::TypeRegistry::instance()->find_conversion(
            get_type<int>(),
            get_type<double>());

    Emitter emitter;
    emitter.emit_constant(5);
    emitter.emit_call_conversion(int_to_double, get_type<double>());
    emitter.emit_constant(std::numeric_limits<int>::max());
    emitter.emit_call_conversion(int_to_double, get_type<double>());
    emitter.emit_make_list(2, get_type<std::vector<double>>());

    const auto list = execute<std::vector<double>>(emitter.release_program());

    ASSERT_EQ(list.size(), 2);
    EXPECT_EQ(list[0], 5.0);
    EXPECT_EQ(list[1], std::numeric_limits<double>::infinity());
}

TEST(BytecodeTests, test_convert_list_elements)
{
    Emitter emitter;
    emitter.emit_constant(1);
    emitter.emit_constant(2);
    emitter.emit_make_list(2, get_type<std::vector<int>>());
    emitter.emit_convert(*semantics::Conversion::resolve(
        get_type<std::vector<int>>(),
        get_type<std::vector<double>>()));

    EXPECT_EQ(
        execute<std::vector<double>>(emitter.release_program()),
        (std::vector<double>{1.0, 2.0}));
}

TEST(BytecodeTests, test_call_places_arguments_by_position)
{
    Emitter emitter;
    // Push the arguments for d, a and b, and leave c empty.
    emitter.emit_constant(4);
    emitter.emit_constant(1);
    emitter.emit_constant(2);
    emitter.emit_call(std::make_shared<EncodeFeature>(), {3, 0, 1});

    EXPECT_EQ(execute<int>(emitter.release_program()), 1294);
}

TEST(BytecodeTests, test_call_error_is_reported_with_trace)
{
    Emitter emitter;

    {
        TraceBlock _(emitter, "Constructing feature 'encode'");
        // The required argument d is missing.
        emitter.emit_constant(1);
        emitter.emit_constant(2);
        emitter.emit_call(std::make_shared<EncodeFeature>(), {0, 1});
    }

    const Program program = emitter.release_program();

    try {
        execute<int>(program);
        FAIL() << "Expected a ContextError.";
    } catch (const ContextError& e) {
        const std::string message = e.what();
        EXPECT_NE(
            message.find("Constructing feature 'encode'"),
            std::string::npos)
            << message;
    }
}

TEST(BytecodeTests, test_values_are_destroyed_after_error)
{
    const auto value = std::make_shared<int>(7);
    const semantics::VariableDefinition variable =
        make_variable<std::shared_ptr<int>>("x");

    // The variable is alive when the call fails.
    Emitter emitter;
    emitter.emit_constant(value);
    emitter.define_local(variable, 0);
    emitter.emit_constant(1);
    emitter.emit_call(std::make_shared<FailFeature>(), {0});
    emitter.emit_end_local(variable);

    const Program program = emitter.release_program();

    EXPECT_THROW(execute<int>(program), ContextError);

    // This test and the constant of the program hold the value.
    EXPECT_EQ(value.use_count(), 2);
}

TEST(BytecodeTests, test_wrong_result_type_throws)
{
    Emitter emitter;
    emitter.emit_constant(1);

    EXPECT_THROW(
        execute<double>(emitter.release_program()),
        std::invalid_argument);
}

TEST(BytecodeTests, test_instructions_share_traces)
{
    Emitter emitter;

    {
        TraceBlock _(emitter, "outer");
        emitter.emit_constant(1);
        {
            TraceBlock _(emitter, "inner");
            emitter.emit_constant(2);
        }
        emitter.emit_make_list(2, get_type<std::vector<int>>());
    }

    const Program program = emitter.release_program();

    ASSERT_EQ(program.instruction_traces.size(), 3);
    ASSERT_EQ(program.traces.size(), 2);
    EXPECT_EQ(program.instruction_traces[0], program.instruction_traces[2]);
    EXPECT_EQ(
        program.traces[program.instruction_traces[1]],
        (std::vector<std::string>{"outer", "inner"}));
}
