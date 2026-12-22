#include "language/bytecode/emitter.h"

#include "language/ast/declaration.h"
#include "language/ast/decorated_expression.h"

#include "language/plugins/plugin.h"

#include <algorithm>
#include <cassert>
#include <utility>

namespace language::bytecode {

void Emitter::emit_constant(std::any value)
{
    const std::size_t index = program.constants.size();
    program.constants.push_back(std::move(value));
    emit(OpCode::PUSH_CONSTANT, index);
}

void Emitter::emit_store_local(const ast::VariableDefinition& definition)
{
    const std::size_t slot = num_live_locals++;
    program.num_local_slots =
        std::max(program.num_local_slots, num_live_locals);

    [[maybe_unused]]
    const bool inserted = local_slots.emplace(&definition, slot).second;
    assert(inserted);

    emit(OpCode::STORE_LOCAL, slot);
}

void Emitter::emit_load_local(const ast::VariableDefinition& definition)
{
    const auto it = local_slots.find(&definition);
    assert(it != local_slots.end());
    emit(OpCode::LOAD_LOCAL, it->second);
}

void Emitter::emit_clear_local(const ast::VariableDefinition& definition)
{
    const auto it = local_slots.find(&definition);
    assert(it != local_slots.end());

    const std::size_t slot = it->second;
    assert(slot + 1 == num_live_locals);

    local_slots.erase(it);
    --num_live_locals;

    emit(OpCode::CLEAR_LOCAL, slot);
}

void Emitter::emit_make_list(std::size_t num_elements)
{
    emit(OpCode::MAKE_LIST, num_elements);
}

void Emitter::emit_negate()
{
    emit(OpCode::NEGATE, 0);
}

void Emitter::emit_convert(
    const plugins::Type& from_type,
    const plugins::Type& to_type)
{
    const std::size_t index = program.conversions.size();
    program.conversions.push_back({&from_type, &to_type});
    emit(OpCode::CONVERT, index);
}

void Emitter::emit_call(
    std::shared_ptr<const plugins::Feature> feature,
    std::vector<std::size_t> argument_positions)
{
    const std::size_t index = program.calls.size();
    program.calls.push_back(
        {feature->get_vm_function(),
         feature->get_arguments().size(),
         std::move(argument_positions)});
    emit(OpCode::CALL, index);
}

void Emitter::emit_call_indirect(std::size_t num_arguments)
{
    emit(OpCode::CALL_INDIRECT, num_arguments);
}

std::size_t Emitter::emit_jump_if_false()
{
    emit(OpCode::JUMP_IF_FALSE, 0);
    return program.instructions.size() - 1;
}

std::size_t Emitter::emit_jump()
{
    emit(OpCode::JUMP, 0);
    return program.instructions.size() - 1;
}

void Emitter::set_jump_target(std::size_t jump)
{
    assert(
        program.instructions[jump].op_code == OpCode::JUMP_IF_FALSE ||
        program.instructions[jump].op_code == OpCode::JUMP);
    program.instructions[jump].operand = program.instructions.size();
}

Program Emitter::release_program()
{
    assert(num_live_locals == 0);
    return std::move(program);
}

void Emitter::emit(OpCode op_code, std::size_t operand)
{
    const auto [it, inserted] =
        trace_indices.try_emplace(block_stack, program.traces.size());

    if (inserted) {
        program.traces.push_back(block_stack);
    }

    program.instructions.push_back({op_code, operand});
    program.instruction_traces.push_back(it->second);
}

Program compile(const ast::DecoratedExpression& expression)
{
    Emitter emitter;

    {
        TraceBlock _(emitter, "Constructing parsed object");
        expression.emit(emitter);
    }

    return emitter.release_program();
}

} // namespace language::bytecode
