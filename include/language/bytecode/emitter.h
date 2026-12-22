#ifndef LANGUAGE_BYTECODE_EMITTER_H
#define LANGUAGE_BYTECODE_EMITTER_H

#include "language/bytecode/program.h"

#include "language/context.h"

#include <any>
#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace language::ast {
class DecoratedExpression;
struct VariableDefinition;
} // namespace language::ast

namespace language::plugins {
class Feature;
} // namespace language::plugins

namespace language::bytecode {

/**
 * @brief Emits the instructions of a program.
 *
 * The emitter is the context of the emission. Errors found during the
 * emission are reported with the trace of the blocks entered so far, and every
 * emitted instruction is annotated with that trace.
 */
class Emitter : public Context {
    Program program;
    std::map<std::vector<std::string>, std::size_t> trace_indices;
    std::unordered_map<const ast::VariableDefinition*, std::size_t> local_slots;
    std::size_t num_live_locals = 0;

public:
    void emit_constant(std::any value);

    /// Assigns a slot to the variable and emits the instruction that stores
    /// the value on top of the stack in it.
    void emit_store_local(const ast::VariableDefinition& definition);

    void emit_load_local(const ast::VariableDefinition& definition);

    /// Emits the instruction that destroys the value of the variable and frees
    /// its slot. Variables must be cleared in the reverse order in which they
    /// were stored.
    void emit_clear_local(const ast::VariableDefinition& definition);

    void emit_make_list(std::size_t num_elements);

    void emit_negate();

    void
    emit_convert(const plugins::Type& from_type, const plugins::Type& to_type);

    void emit_call(
        std::shared_ptr<const plugins::Feature> feature,
        std::vector<std::size_t> argument_positions);

    /// Emits the call of a function value, which is pushed before its
    /// arguments.
    void emit_call_indirect(std::size_t num_arguments);

    /// Emits a jump that is taken if the popped bool is false, and returns
    /// it. Its target is set with set_jump_target.
    std::size_t emit_jump_if_false();

    /// Emits a jump and returns it. Its target is set with set_jump_target.
    std::size_t emit_jump();

    /// Sets the target of the jump to the next emitted instruction.
    void set_jump_target(std::size_t jump);

    Program release_program();

private:
    void emit(OpCode op_code, std::size_t operand);
};

/// Compiles a decorated expression into a program that constructs its value.
Program compile(const ast::DecoratedExpression& expression);

} // namespace language::bytecode

#endif
