#include "language/bytecode/emitter.h"

#include "language/semantics/declaration.h"
#include "language/semantics/decorated_expression.h"

#include "language/bindings/feature.h"
#include "language/semantics/types.h"

#include <algorithm>
#include <cassert>
#include <ranges>
#include <utility>

namespace language::bytecode {

namespace {
std::size_t align_up(std::size_t offset, std::size_t alignment)
{
    return (offset + alignment - 1) / alignment * alignment;
}

std::vector<std::size_t> get_offsets(const std::vector<Slot>& slots)
{
    std::vector<std::size_t> offsets;
    offsets.reserve(slots.size());
    for (const Slot& slot : slots) {
        offsets.push_back(slot.offset);
    }
    return offsets;
}
} // namespace

void Emitter::emit_constant(Constant constant)
{
    const Slot to = allocate(constant.get_operations());
    const std::size_t index = program.constants.size();
    program.constants.push_back(std::move(constant));
    emit(PushConstant{index, to.offset});
    state.operands.push_back(to);
}

void Emitter::define_local(
    const semantics::VariableDefinition& definition,
    std::size_t num_uses)
{
    [[maybe_unused]]
    const bool inserted =
        state.locals
            .emplace(
                &definition,
                LocalVariable{.slot = pop(), .remaining_uses = num_uses})
            .second;
    assert(inserted);
}

void Emitter::emit_load_local(const semantics::VariableDefinition& definition)
{
    LocalVariable& local = state.locals.at(&definition);
    assert(local.remaining_uses > 0);

    const Slot to = allocate(*local.slot.operations);

    if (--local.remaining_uses == 0) {
        emit(Move{local.slot, to.offset});
    } else {
        if (!local.slot.operations->copy_construct) {
            error(
                "The value of the variable '{}' of type '{}' cannot be copied, "
                "so the variable can only be used once.",
                definition.identifier,
                definition.type->name());
        }

        emit(Copy{local.slot, to.offset});
    }

    state.operands.push_back(to);
}

void Emitter::emit_end_local(const semantics::VariableDefinition& definition)
{
    const auto it = state.locals.find(&definition);
    assert(it != state.locals.end());

    emit(Destroy{it->second.slot});
    free(it->second.slot);
    state.locals.erase(it);
}

void Emitter::emit_make_list(
    std::size_t num_elements,
    const semantics::Type& type)
{
    if (type.is_empty_list_type()) {
        assert(num_elements == 0);
        emit_constant(semantics::EmptyList{});
        return;
    }

    const Slot list = allocate(get_value_operations(type));
    const std::vector<Slot> elements = pop(num_elements);
    emit(MakeList{list, get_offsets(elements)});

    for (const Slot& element : elements) {
        free(element);
    }

    state.operands.push_back(list);
}

void Emitter::emit_negate(NumberType type)
{
    assert(!state.operands.empty());
    emit(Negate{.type = type, .value = state.operands.back()});
}

void Emitter::emit_arithmetic(ArithmeticOperator op, NumberType type)
{
    assert(state.operands.size() >= 2);
    const Slot right = pop();
    emit(
        Arithmetic{.op = op,
                   .type = type,
                   .left = state.operands.back(),
                   .right = right});
    free(right);
}

void Emitter::emit_convert(const semantics::Conversion& conversion)
{
    const Slot to = allocate(get_value_operations(conversion.get_to_type()));
    const Slot from = pop();
    emit(Convert{conversion, from, to});
    free(from);
    state.operands.push_back(to);
}

void Emitter::emit_call_conversion(
    semantics::ConversionFunction function,
    const semantics::Type& to_type)
{
    const Slot to = allocate(get_value_operations(to_type));
    const Slot from = pop();
    emit(CallConversion{function, from, to});
    free(from);
    state.operands.push_back(to);
}

void Emitter::emit_call(
    std::shared_ptr<const bindings::Feature> feature,
    std::vector<std::size_t> argument_positions)
{
    const Slot result = allocate(get_value_operations(feature->get_type()));
    std::vector<Slot> arguments = pop(argument_positions.size());

    for (const Slot& argument : arguments) {
        free(argument);
    }

    emit(
        Call{feature->get_vm_function(),
             feature->get_arguments().size(),
             std::move(argument_positions),
             std::move(arguments),
             result});

    state.operands.push_back(result);
}

void Emitter::emit_call_indirect(
    std::size_t num_arguments,
    const semantics::Type& result_type)
{
    const Slot result = allocate(get_value_operations(result_type));
    std::vector<Slot> arguments = pop(num_arguments);
    const Slot callee = pop();

    free(callee);
    for (const Slot& argument : arguments) {
        free(argument);
    }

    emit(CallIndirect{callee, std::move(arguments), result});
    state.operands.push_back(result);
}

void Emitter::emit_lambda(
    const semantics::DecoratedLambdaExpression& lambda,
    const std::vector<const semantics::VariableDefinition*>& parameters,
    const semantics::VariableUses& uses,
    const std::function<void()>& emit_body)
{
    // The body is only executed by calls, so the code jumps over it.
    const std::size_t jump_over_body = program.instructions.size();
    emit(Jump{0});

    State outer_state = std::exchange(state, {});
    const Frame outer_frame = std::exchange(frame, {});
    const std::size_t outer_trace_base =
        std::exchange(trace_base, block_stack.size());

    LambdaFunction function{.entry = program.instructions.size(),
                            .parameters = {},
                            .result = nullptr,
                            .frame = {}};

    {
        TraceBlock _(*this, "Executing the body of the lambda");

        for (const semantics::VariableDefinition* parameter : parameters) {
            const Slot slot = allocate(get_value_operations(*parameter->type));
            function.parameters.push_back(slot.offset);

            const auto it = uses.find(parameter);
            state.locals.emplace(
                parameter,
                LocalVariable{.slot = slot,
                              .remaining_uses =
                                  it == uses.end() ? 0 : it->second});
        }

        emit_body();

        const Slot result = pop();
        for (const semantics::VariableDefinition* parameter :
             std::views::reverse(parameters)) {
            emit_end_local(*parameter);
        }

        emit(Return{result});
        free(result);
        function.result = result.operations;
    }

    assert(state.allocations.empty());
    assert(state.operands.empty());
    assert(state.locals.empty());
    function.frame = frame;

    state = std::move(outer_state);
    frame = outer_frame;
    trace_base = outer_trace_base;

    std::get<Jump>(program.instructions[jump_over_body]).target =
        program.instructions.size();

    [[maybe_unused]]
    const bool inserted = lambdas.emplace(&lambda, std::move(function)).second;
    assert(inserted);

    emit_constant(semantics::LambdaValue{});
}

void Emitter::emit_call_lambda(
    const semantics::DecoratedLambdaExpression& lambda,
    std::size_t num_arguments)
{
    // The lambda is emitted before its calls, because it is the value of the
    // variable that the calls name.
    const auto it = lambdas.find(&lambda);
    assert(it != lambdas.end());
    const LambdaFunction& function = it->second;
    assert(function.parameters.size() == num_arguments);

    const Slot result = allocate(*function.result);
    std::vector<Slot> arguments = pop(num_arguments);
    const Slot callee = pop();

    // The stack frame of the lambda is above all values that are alive. The
    // stack frame of the caller is aligned for the stack frame of the lambda.
    const std::size_t frame_offset = align_up(
        result.offset + result.operations->size,
        function.frame.alignment);
    frame.size = std::max(frame.size, frame_offset + function.frame.size);
    frame.alignment = std::max(frame.alignment, function.frame.alignment);

    free(callee);
    for (const Slot& argument : arguments) {
        free(argument);
    }

    emit(
        CallLambda{callee,
                   std::move(arguments),
                   function.parameters,
                   frame_offset,
                   function.entry,
                   result});
    state.operands.push_back(result);
}

void Emitter::emit_conditional(
    const semantics::Type& type,
    const semantics::VariableUses& then_uses,
    const semantics::VariableUses& else_uses,
    const std::function<void()>& emit_then,
    const std::function<void()>& emit_else)
{
    const Slot condition = pop();
    const std::size_t jump_to_else = program.instructions.size();
    emit(JumpIfFalse{condition, 0});
    free(condition);

    const Slot result = allocate(get_value_operations(type));
    const State start = state;

    // Each branch only uses the variables that the other branch does not use.
    const auto skip_uses = [this](const semantics::VariableUses& uses) {
        for (const auto& [definition, num_uses] : uses) {
            if (const auto it = state.locals.find(definition);
                it != state.locals.end()) {
                it->second.remaining_uses -= num_uses;
            }
        }
    };

    skip_uses(else_uses);
    emit_then();
    finish_branch(result);

    const std::size_t jump_to_end = program.instructions.size();
    emit(Jump{0});
    std::get<JumpIfFalse>(program.instructions[jump_to_else]).target =
        program.instructions.size();

    [[maybe_unused]]
    const State then_end = state;
    state = start;

    skip_uses(then_uses);
    emit_else();
    finish_branch(result);

    assert(state.allocations == then_end.allocations);
    assert(state.operands == then_end.operands);

    std::get<Jump>(program.instructions[jump_to_end]).target =
        program.instructions.size();
}

Program Emitter::release_program()
{
    assert(state.operands.size() == 1);
    assert(state.allocations.size() == 1);
    assert(state.locals.empty());
    program.result = state.operands.back();
    program.buffer_size = frame.size;
    program.buffer_alignment = frame.alignment;
    return std::move(program);
}

const plugins::ValueOperations&
Emitter::get_value_operations(const semantics::Type& type) const
{
    const plugins::ValueOperations* operations = type.get_value_operations();
    if (!operations) {
        if (type.is_list_type()) {
            error(
                "The values of type '{}' cannot be constructed: lists cannot "
                "be nested more than {} times.",
                type.name(),
                plugins::MAX_LIST_DEPTH);
        }

        error("The values of type '{}' cannot be constructed.", type.name());
    }

    return *operations;
}

Slot Emitter::allocate(const plugins::ValueOperations& operations)
{
    const std::size_t top = state.allocations.empty()
                                ? 0
                                : state.allocations.back().offset +
                                      state.allocations.back().operations->size;
    const Slot slot{align_up(top, operations.alignment), &operations};

    state.allocations.push_back(slot);
    frame.size = std::max(frame.size, slot.offset + operations.size);
    frame.alignment = std::max(frame.alignment, operations.alignment);

    return slot;
}

void Emitter::free(const Slot& slot)
{
    const auto it = std::ranges::find(state.allocations, slot);
    assert(it != state.allocations.end());
    state.allocations.erase(it);
}

Slot Emitter::pop()
{
    assert(!state.operands.empty());
    const Slot slot = state.operands.back();
    state.operands.pop_back();
    return slot;
}

std::vector<Slot> Emitter::pop(std::size_t num_operands)
{
    assert(state.operands.size() >= num_operands);
    const auto first = std::prev(state.operands.end(), num_operands);
    std::vector<Slot> slots(first, state.operands.end());
    state.operands.erase(first, state.operands.end());
    return slots;
}

void Emitter::finish_branch(const Slot& result)
{
    const Slot value = pop();
    emit(Move{value, result.offset});
    emit(Destroy{value});
    free(value);
    state.operands.push_back(result);
}

void Emitter::emit(Instruction instruction)
{
    std::vector<std::string> trace(
        block_stack.begin() + trace_base,
        block_stack.end());
    const auto [it, inserted] =
        trace_indices.try_emplace(trace, program.traces.size());

    if (inserted) {
        program.traces.push_back(std::move(trace));
    }

    program.instructions.push_back(std::move(instruction));
    program.instruction_traces.push_back(it->second);
}

Program compile(const semantics::DecoratedExpression& expression)
{
    Emitter emitter;

    {
        TraceBlock _(emitter, "Constructing parsed object");
        expression.emit(emitter);
    }

    return emitter.release_program();
}

} // namespace language::bytecode
