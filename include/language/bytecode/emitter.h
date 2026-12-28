#ifndef LANGUAGE_BYTECODE_EMITTER_H
#define LANGUAGE_BYTECODE_EMITTER_H

#include "language/bytecode/program.h"

#include "language/semantics/decorated_expression.h"

#include "language/context.h"

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace language::semantics {
class DecoratedLambdaExpression;
struct VariableDefinition;
} // namespace language::semantics

namespace language::bindings {
class Feature;
} // namespace language::bindings

namespace language::semantics {
class Type;
} // namespace language::semantics

namespace language::bytecode {

/**
 * @brief Emits the instructions of a program.
 *
 * The emitter is the context of the emission. Errors found during the
 * emission are reported with the trace of the blocks entered so far, and every
 * emitted instruction is annotated with that trace.
 *
 * The emitter fixes the layout of the buffer of the virtual machine. It keeps
 * a stack of the values that the emitted instructions construct, like the
 * operand stack of a stack machine, and places every value above all values
 * that are alive when it is constructed.
 *
 * The value of a variable stays where it was constructed and is destroyed at
 * the end of the scope of the variable, as in C++. The last use of a variable
 * moves its value, the uses before copy it. The moved-from value is destroyed
 * at the end of the scope as well.
 *
 * The body of a lambda is emitted once, with a stack frame of its own. A call
 * of the lambda places the stack frame above all values that are alive in the
 * stack frame of the caller. Since lambdas cannot call themselves, the size of
 * the buffer is known when the program is compiled.
 */
class Emitter : public Context {
    struct LocalVariable {
        Slot slot;
        std::size_t remaining_uses;
    };

    // The size and the alignment that a stack frame needs, including the stack
    // frames of the calls in it.
    struct Frame {
        std::size_t size = 0;
        std::size_t alignment = 1;
    };

    // The emitted body of a lambda.
    struct LambdaFunction {
        std::size_t entry;
        std::vector<std::size_t> parameters;
        const plugins::ValueOperations* result;
        Frame frame;
    };

    // The part of the emitter that the branches of a conditional start from.
    struct State {
        // The values that are alive, ordered by their offsets.
        std::vector<Slot> allocations;

        // The values that are pushed and not consumed yet.
        std::vector<Slot> operands;

        std::unordered_map<const semantics::VariableDefinition*, LocalVariable>
            locals;
    };

    Program program;
    std::map<std::vector<std::string>, std::size_t> trace_indices;
    State state;

    // The stack frame of the code that is emitted.
    Frame frame;

    std::unordered_map<
        const semantics::DecoratedLambdaExpression*,
        LambdaFunction>
        lambdas;

    /*
      The number of blocks of the trace that are left out of the traces of the
      instructions. The instructions of the body of a lambda leave out the
      blocks outside of the body, because the virtual machine prefixes their
      traces with the trace of the call.
    */
    std::size_t trace_base = 0;

public:
    template <typename T>
    void emit_constant(T value)
    {
        static_assert(
            std::is_copy_constructible_v<T>,
            "Constants are copied whenever the program is executed.");
        emit_constant(Constant(std::move(value)));
    }

    void emit_constant(Constant constant);

    /// Turns the value on top of the stack into the value of the variable,
    /// which is used the given number of times.
    void define_local(
        const semantics::VariableDefinition& definition,
        std::size_t num_uses);

    /// Emits the use of the variable, which moves the value of the variable if
    /// it is the last use and copies it otherwise.
    void emit_load_local(const semantics::VariableDefinition& definition);

    /// Emits the destruction of the value of the variable at the end of its
    /// scope.
    void emit_end_local(const semantics::VariableDefinition& definition);

    void emit_make_list(std::size_t num_elements, const semantics::Type& type);

    // Negates the number of the type on top of the stack.
    void emit_negate(NumberType type);

    // Applies the operator to the two numbers of the type on top of the stack,
    // which are replaced by the result.
    void emit_arithmetic(ArithmeticOperator op, NumberType type);

    // Converts the value on top of the stack by the conversion.
    void emit_convert(const semantics::Conversion& conversion);

    // Converts the value on top of the stack into a value of the type by the
    // conversion function.
    void emit_call_conversion(
        semantics::ConversionFunction function,
        const semantics::Type& to_type);

    void emit_call(
        std::shared_ptr<const bindings::Feature> feature,
        std::vector<std::size_t> argument_positions);

    /// Emits the call of a function value, which is pushed before its
    /// arguments.
    void emit_call_indirect(
        std::size_t num_arguments,
        const semantics::Type& result_type);

    /**
     * @brief Emits a conditional with the value of the given type, whose
     * condition is on top of the stack.
     *
     * The uses give the number of uses of the variables in each branch, so
     * that each branch moves the variables it uses last. Both branches move
     * their value into the same slot.
     */
    /**
     * @brief Emits the lambda, whose value is pushed, and its body.
     *
     * The uses give the number of uses of the parameters in the body, so that
     * the last use moves the value of a parameter. The body is emitted by
     * emit_body and pushes the result of the lambda.
     */
    void emit_lambda(
        const semantics::DecoratedLambdaExpression& lambda,
        const std::vector<const semantics::VariableDefinition*>& parameters,
        const semantics::VariableUses& uses,
        const std::function<void()>& emit_body);

    /// Emits the call of the emitted lambda, which is pushed before the
    /// arguments for its parameters.
    void emit_call_lambda(
        const semantics::DecoratedLambdaExpression& lambda,
        std::size_t num_arguments);

    void emit_conditional(
        const semantics::Type& type,
        const semantics::VariableUses& then_uses,
        const semantics::VariableUses& else_uses,
        const std::function<void()>& emit_then,
        const std::function<void()>& emit_else);

    Program release_program();

private:
    const plugins::ValueOperations&
    get_value_operations(const semantics::Type& type) const;

    Slot allocate(const plugins::ValueOperations& operations);

    void free(const Slot& slot);

    Slot pop();

    // The values of the topmost operands, in the order in which they were
    // pushed.
    std::vector<Slot> pop(std::size_t num_operands);

    void finish_branch(const Slot& result);

    void emit(Instruction instruction);
};

/// Compiles a decorated expression into a program that constructs its value.
Program compile(const semantics::DecoratedExpression& expression);

} // namespace language::bytecode

#endif
