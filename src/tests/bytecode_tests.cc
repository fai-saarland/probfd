#include <gtest/gtest.h>

#include "language/bytecode/emitter.h"
#include "language/bytecode/program.h"
#include "language/bytecode/virtual_machine.h"

#include "language/ast/declaration.h"
#include "language/ast/decorated_expression.h"

#include "language/context.h"

#include "language/plugins/argument.h"
#include "language/plugins/plugin.h"
#include "language/plugins/type_registry.h"

#include <any>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

using namespace language;
using namespace language::bytecode;

namespace {

// Encodes the parameters as the digits of the result, a missing value as 9.
constexpr auto encode =
    [](std::tuple<int, int> t, std::optional<int> c, int d) {
        return std::get<0>(t) * 1000 + std::get<1>(t) * 100 +
               c.value_or(9) * 10 + d;
    };

class EncodeFeature : public plugins::FunctionFeature<int, encode> {
public:
    EncodeFeature()
        : FunctionFeature(
              "encode",
              plugins::join_arguments(
                  plugins::Argument("a"),
                  plugins::Argument("b")),
              plugins::Argument("c"),
              plugins::Argument("d"))
    {
    }
};

ast::VariableDefinition make_variable(std::string name)
{
    return ast::VariableDefinition(std::move(name), nullptr);
}

} // namespace

TEST(BytecodeTests, test_constant)
{
    Emitter emitter;
    emitter.emit_constant(42);

    EXPECT_EQ(std::any_cast<int>(execute(emitter.release_program())), 42);
}

TEST(BytecodeTests, test_negate)
{
    Emitter emitter;
    emitter.emit_constant(42);
    emitter.emit_negate();

    EXPECT_EQ(std::any_cast<int>(execute(emitter.release_program())), -42);
}

TEST(BytecodeTests, test_list_keeps_order)
{
    Emitter emitter;
    emitter.emit_constant(1);
    emitter.emit_constant(2);
    emitter.emit_constant(3);
    emitter.emit_make_list(2);
    emitter.emit_make_list(2);

    const auto list = std::any_cast<std::vector<std::any>>(
        execute(emitter.release_program()));

    ASSERT_EQ(list.size(), 2);
    EXPECT_EQ(std::any_cast<int>(list[0]), 1);

    const auto nested = std::any_cast<std::vector<std::any>>(list[1]);
    ASSERT_EQ(nested.size(), 2);
    EXPECT_EQ(std::any_cast<int>(nested[0]), 2);
    EXPECT_EQ(std::any_cast<int>(nested[1]), 3);
}

TEST(BytecodeTests, test_empty_list)
{
    Emitter emitter;
    emitter.emit_make_list(0);

    const auto list = std::any_cast<std::vector<std::any>>(
        execute(emitter.release_program()));

    EXPECT_TRUE(list.empty());
}

TEST(BytecodeTests, test_variable_uses_share_the_value)
{
    const auto value = std::make_shared<int>(7);
    const ast::VariableDefinition variable = make_variable("x");

    Emitter emitter;
    emitter.emit_constant(value);
    emitter.emit_store_local(variable);
    emitter.emit_load_local(variable);
    emitter.emit_load_local(variable);
    emitter.emit_make_list(2);
    emitter.emit_clear_local(variable);

    const Program program = emitter.release_program();
    EXPECT_EQ(program.num_local_slots, 1);

    const auto list = std::any_cast<std::vector<std::any>>(execute(program));

    ASSERT_EQ(list.size(), 2);
    EXPECT_EQ(std::any_cast<std::shared_ptr<int>>(list[0]), value);
    EXPECT_EQ(std::any_cast<std::shared_ptr<int>>(list[1]), value);

    // This test, the constant of the program and the two list elements hold
    // the value. The local variable released it when it was cleared.
    EXPECT_EQ(value.use_count(), 4);
}

TEST(BytecodeTests, test_freed_slots_are_reused)
{
    const ast::VariableDefinition x = make_variable("x");
    const ast::VariableDefinition y = make_variable("y");
    const ast::VariableDefinition z = make_variable("z");

    Emitter emitter;
    emitter.emit_constant(1);
    emitter.emit_store_local(x);
    emitter.emit_constant(2);
    emitter.emit_store_local(y);
    emitter.emit_clear_local(y);
    emitter.emit_constant(3);
    emitter.emit_store_local(z);
    emitter.emit_load_local(x);
    emitter.emit_load_local(z);
    emitter.emit_make_list(2);
    emitter.emit_clear_local(z);
    emitter.emit_clear_local(x);

    const Program program = emitter.release_program();
    EXPECT_EQ(program.num_local_slots, 2);

    const auto list = std::any_cast<std::vector<std::any>>(execute(program));

    ASSERT_EQ(list.size(), 2);
    EXPECT_EQ(std::any_cast<int>(list[0]), 1);
    EXPECT_EQ(std::any_cast<int>(list[1]), 3);
}

TEST(BytecodeTests, test_convert_int_to_double)
{
    plugins::TypeRegistry& registry = *plugins::TypeRegistry::instance();

    Emitter emitter;
    emitter.emit_constant(5);
    emitter.emit_convert(registry.get_type<int>(), registry.get_type<double>());
    emitter.emit_constant(std::numeric_limits<int>::max());
    emitter.emit_convert(registry.get_type<int>(), registry.get_type<double>());
    emitter.emit_make_list(2);

    const auto list = std::any_cast<std::vector<std::any>>(
        execute(emitter.release_program()));

    ASSERT_EQ(list.size(), 2);
    EXPECT_EQ(std::any_cast<double>(list[0]), 5.0);
    EXPECT_EQ(
        std::any_cast<double>(list[1]),
        std::numeric_limits<double>::infinity());
}

TEST(BytecodeTests, test_call_places_arguments_by_position)
{
    Emitter emitter;
    // Push the arguments for d, a and b, and leave c empty.
    emitter.emit_constant(4);
    emitter.emit_constant(1);
    emitter.emit_constant(2);
    emitter.emit_call(std::make_shared<EncodeFeature>(), {3, 0, 1});

    EXPECT_EQ(std::any_cast<int>(execute(emitter.release_program())), 1294);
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
        execute(program);
        FAIL() << "Expected a ContextError.";
    } catch (const ContextError& e) {
        const std::string message = e.what();
        EXPECT_NE(
            message.find("Constructing feature 'encode'"),
            std::string::npos)
            << message;
    }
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
        emitter.emit_make_list(2);
    }

    const Program program = emitter.release_program();

    ASSERT_EQ(program.instruction_traces.size(), 3);
    ASSERT_EQ(program.traces.size(), 2);
    EXPECT_EQ(program.instruction_traces[0], program.instruction_traces[2]);
    EXPECT_EQ(
        program.traces[program.instruction_traces[1]],
        (std::vector<std::string>{"outer", "inner"}));
}
