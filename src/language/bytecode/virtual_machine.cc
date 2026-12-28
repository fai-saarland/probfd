#include "language/bytecode/virtual_machine.h"

#include "language/bytecode/program.h"

#include "language/context.h"

#include "language/plugins/function_value.h"
#include "language/plugins/value_operations.h"
#include "language/semantics/types.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <exception>
#include <format>
#include <limits>
#include <new>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace language::bytecode {

namespace {

std::string_view get_symbol(ArithmeticOperator op)
{
    switch (op) {
    case ArithmeticOperator::ADD: return "+";
    case ArithmeticOperator::SUBTRACT: return "-";
    case ArithmeticOperator::MULTIPLY: return "*";
    case ArithmeticOperator::DIVIDE: return "/";
    case ArithmeticOperator::REMAINDER: return "%";
    }
    std::unreachable();
}

// The largest and the smallest int represent infinity and -infinity.
std::string format_int(int value)
{
    if (value == std::numeric_limits<int>::max()) return "infinity";
    if (value == std::numeric_limits<int>::min()) return "-infinity";
    return std::to_string(value);
}

/*
  Applies the operator to the ints as in C++, but throws std::invalid_argument
  if an operand is infinite, if the result is not a finite int, or if the
  divisor is zero.
*/
int apply(ArithmeticOperator op, int left, int right)
{
    constexpr int max = std::numeric_limits<int>::max();
    constexpr int min = std::numeric_limits<int>::min();

    const std::string expression = std::format(
        "{} {} {}",
        format_int(left),
        get_symbol(op),
        format_int(right));

    if (left == max || left == min || right == max || right == min) {
        throw std::invalid_argument(
            std::format(
                "The operands of '{}' must be finite ints: {}",
                get_symbol(op),
                expression));
    }

    // The result of two finite ints fits into a long long.
    const long long l = left;
    const long long r = right;
    long long result = 0;
    switch (op) {
    case ArithmeticOperator::ADD: result = l + r; break;
    case ArithmeticOperator::SUBTRACT: result = l - r; break;
    case ArithmeticOperator::MULTIPLY: result = l * r; break;
    case ArithmeticOperator::DIVIDE:
    case ArithmeticOperator::REMAINDER:
        if (r == 0) {
            throw std::invalid_argument(
                std::format("Division by zero: {}", expression));
        }
        result = op == ArithmeticOperator::DIVIDE ? l / r : l % r;
        break;
    }

    if (result <= min || result >= max) {
        throw std::invalid_argument(
            std::format(
                "The result of {} is outside of the range of the finite ints.",
                expression));
    }

    return static_cast<int>(result);
}

// Applies the operator to the doubles as in C++.
double apply(ArithmeticOperator op, double left, double right)
{
    switch (op) {
    case ArithmeticOperator::ADD: return left + right;
    case ArithmeticOperator::SUBTRACT: return left - right;
    case ArithmeticOperator::MULTIPLY: return left * right;
    case ArithmeticOperator::DIVIDE: return left / right;
    case ArithmeticOperator::REMAINDER: break;
    }
    std::unreachable();
}

/**
 * @brief The context of an execution.
 *
 * The trace of the context is set to the trace of an instruction only while
 * the instruction may report an error, so that the error is reported with the
 * trace of the instruction.
 */
class ExecutionContext : public Context {
public:
    ~ExecutionContext() override
    {
        // The trace is not built from blocks, so it may be left non-empty by
        // an error.
        block_stack.clear();
    }

    void set_trace(const std::vector<std::string>& trace)
    {
        block_stack = trace;
    }

    void clear_trace()
    {
        block_stack.clear();
    }
};

class VirtualMachine {
    // A call of a lambda whose body is executed.
    struct ActiveCall {
        // The index of the CallLambda instruction.
        std::size_t call;

        // The offset of the stack frame of the caller.
        std::size_t frame;

        // The result of the call, at its offset in the buffer.
        Slot result;
    };

    const Program& program;
    ExecutionContext context;
    std::byte* buffer;

    // The offset of the stack frame of the executed code in the buffer.
    std::size_t frame = 0;

    std::vector<ActiveCall> calls;

    // The values that are alive, at their offsets in the buffer, in the order
    // in which they were constructed.
    std::vector<Slot> alive;

public:
    explicit VirtualMachine(const Program& program)
        : program(program)
        , buffer(
              static_cast<std::byte*>(::operator new(
                  std::max<std::size_t>(program.buffer_size, 1),
                  std::align_val_t(program.buffer_alignment))))
    {
    }

    ~VirtualMachine()
    {
        // Destroys the values that an error left alive.
        for (const Slot& slot : alive | std::views::reverse) {
            slot.operations->destroy(buffer + slot.offset);
        }

        ::operator delete(buffer, std::align_val_t(program.buffer_alignment));
    }

    VirtualMachine(const VirtualMachine&) = delete;
    VirtualMachine& operator=(const VirtualMachine&) = delete;

    void run(void* result)
    {
        std::size_t next = 0;
        while (next != program.instructions.size()) {
            next = std::visit(
                [this, next](const auto& instruction) {
                    return execute(next, instruction);
                },
                program.instructions[next]);
        }

        assert(calls.empty());
        assert(alive.size() == 1 && alive.back() == program.result);
        program.result.operations->move_construct(
            result,
            at(program.result.offset));
        destroy(program.result);
    }

private:
    // The storage at the offset in the stack frame of the executed code.
    void* at(std::size_t offset) const
    {
        return buffer + frame + offset;
    }

    // The slot at its offset in the buffer.
    Slot get_buffer_slot(const Slot& slot) const
    {
        return {frame + slot.offset, slot.operations};
    }

    /*
      The trace of the instruction. The trace of an instruction in the body of
      a lambda starts in the body, so it is prefixed with the traces of the
      calls that are executed.
    */
    std::vector<std::string> get_trace(std::size_t instruction) const
    {
        std::vector<std::string> trace;
        for (const ActiveCall& call : calls) {
            trace.append_range(
                program.traces[program.instruction_traces[call.call]]);
        }

        trace.append_range(
            program.traces[program.instruction_traces[instruction]]);
        return trace;
    }

    void constructed(const Slot& slot)
    {
        alive.push_back(get_buffer_slot(slot));
    }

    void destroy(const Slot& slot)
    {
        const Slot buffer_slot = get_buffer_slot(slot);
        const auto it =
            std::ranges::find(alive | std::views::reverse, buffer_slot);
        assert(it != alive.rend());
        alive.erase(std::prev(it.base()));
        buffer_slot.operations->destroy(buffer + buffer_slot.offset);
    }

    std::size_t execute(std::size_t instruction, const PushConstant& push)
    {
        const Constant& constant = program.constants[push.constant];
        constant.get_operations().copy_construct(at(push.to), constant.get());
        constructed({push.to, &constant.get_operations()});
        return instruction + 1;
    }

    std::size_t execute(std::size_t instruction, const Copy& copy)
    {
        copy.from.operations->copy_construct(at(copy.to), at(copy.from.offset));
        constructed({copy.to, copy.from.operations});
        return instruction + 1;
    }

    std::size_t execute(std::size_t instruction, const Move& move)
    {
        move.from.operations->move_construct(at(move.to), at(move.from.offset));
        constructed({move.to, move.from.operations});
        return instruction + 1;
    }

    std::size_t execute(std::size_t instruction, const Destroy& destruction)
    {
        destroy(destruction.value);
        return instruction + 1;
    }

    std::size_t execute(std::size_t instruction, const MakeList& make_list)
    {
        const plugins::ListOperations& list = *make_list.list.operations->list;
        void* storage = at(make_list.list.offset);

        list.construct_empty(storage, make_list.elements.size());
        constructed(make_list.list);

        for (const std::size_t element : make_list.elements) {
            list.append(storage, at(element));
            destroy({element, list.element});
        }

        return instruction + 1;
    }

    std::size_t execute(std::size_t instruction, const Negate& negate)
    {
        void* value = at(negate.value.offset);
        if (negate.value.operations->type == typeid(int)) {
            // The largest and the smallest int represent infinity and
            // -infinity, so negating one gives the other.
            int& number = *static_cast<int*>(value);
            if (number == std::numeric_limits<int>::max()) {
                number = std::numeric_limits<int>::min();
            } else if (number == std::numeric_limits<int>::min()) {
                number = std::numeric_limits<int>::max();
            } else {
                number = -number;
            }
        } else {
            assert(negate.value.operations->type == typeid(double));
            double& number = *static_cast<double*>(value);
            number = -number;
        }
        return instruction + 1;
    }

    std::size_t execute(std::size_t instruction, const Arithmetic& arithmetic)
    {
        void* left = at(arithmetic.left.offset);
        const void* right = at(arithmetic.right.offset);
        if (arithmetic.left.operations->type == typeid(int)) {
            int& result = *static_cast<int*>(left);
            const int other = *static_cast<const int*>(right);
            report_errors(get_trace(instruction), [&] {
                result = apply(arithmetic.op, result, other);
            });
        } else {
            assert(arithmetic.left.operations->type == typeid(double));
            double& result = *static_cast<double*>(left);
            result = apply(
                arithmetic.op,
                result,
                *static_cast<const double*>(right));
        }
        destroy(arithmetic.right);
        return instruction + 1;
    }

    std::size_t execute(std::size_t instruction, const Convert& convert)
    {
        // A converting constructor may report an error by an exception.
        report_errors(get_trace(instruction), [&] {
            convert.conversion.apply(
                at(convert.from.offset),
                at(convert.to.offset));
        });

        constructed(convert.to);
        destroy(convert.from);
        return instruction + 1;
    }

    std::size_t execute(std::size_t instruction, const CallConversion& call)
    {
        // A converting constructor may report an error by an exception.
        report_errors(get_trace(instruction), [&] {
            call.function(at(call.from.offset), at(call.to.offset));
        });

        constructed(call.to);
        destroy(call.from);
        return instruction + 1;
    }

    std::size_t execute(std::size_t instruction, const Call& call)
    {
        std::vector<plugins::ArgumentValue> arguments(
            call.num_parameters,
            {nullptr, nullptr});
        for (std::size_t i = 0; i != call.arguments.size(); ++i) {
            const Slot& argument = call.arguments[i];
            arguments[call.argument_positions[i]] = {at(argument.offset),
                                                     argument.operations};
        }

        // The trace of the instruction ends with the block of the feature.
        report_errors(get_trace(instruction), [&] {
            call.function(arguments, at(call.result.offset));
        });
        constructed(call.result);

        for (const Slot& argument : call.arguments | std::views::reverse) {
            destroy(argument);
        }

        return instruction + 1;
    }

    std::size_t execute(std::size_t instruction, const CallIndirect& call)
    {
        const auto& function =
            *static_cast<const plugins::FunctionValue*>(at(call.callee.offset));

        std::vector<plugins::ArgumentValue> arguments;
        arguments.reserve(call.arguments.size());
        for (const Slot& argument : call.arguments) {
            arguments.push_back({at(argument.offset), argument.operations});
        }

        // The feature is only known now, so its block is added to the trace
        // of the instruction.
        std::vector<std::string> trace = get_trace(instruction);
        trace.push_back(std::format("Constructing feature '{}'", function.key));

        report_errors(trace, [&] {
            function.function(arguments, at(call.result.offset));
        });
        constructed(call.result);

        for (const Slot& argument : call.arguments | std::views::reverse) {
            destroy(argument);
        }
        destroy(call.callee);

        return instruction + 1;
    }

    std::size_t execute(std::size_t instruction, const CallLambda& call)
    {
        const std::size_t lambda_frame = frame + call.frame;
        for (std::size_t i = 0; i != call.arguments.size(); ++i) {
            const Slot& argument = call.arguments[i];
            const std::size_t parameter = lambda_frame + call.parameters[i];
            argument.operations->move_construct(
                buffer + parameter,
                at(argument.offset));
            alive.push_back({parameter, argument.operations});
        }

        for (const Slot& argument : call.arguments | std::views::reverse) {
            destroy(argument);
        }
        destroy(call.callee);

        calls.push_back(
            {.call = instruction,
             .frame = frame,
             .result = get_buffer_slot(call.result)});
        frame = lambda_frame;
        return call.entry;
    }

    std::size_t execute(std::size_t, const Return& return_)
    {
        assert(!calls.empty());
        const ActiveCall call = calls.back();
        calls.pop_back();

        call.result.operations->move_construct(
            buffer + call.result.offset,
            at(return_.value.offset));
        alive.push_back(call.result);
        destroy(return_.value);

        frame = call.frame;
        return call.call + 1;
    }

    std::size_t execute(std::size_t instruction, const JumpIfFalse& jump)
    {
        const bool condition =
            *static_cast<const bool*>(at(jump.condition.offset));
        destroy(jump.condition);
        return condition ? instruction + 1 : jump.target;
    }

    std::size_t execute(std::size_t, const Jump& jump)
    {
        return jump.target;
    }

    /*
      Calls construct_component. The constructors of the components report
      invalid arguments by throwing an exception. Report it with the trace of
      the call, so that the error message shows the trace to the feature.
    */
    template <typename F>
    void
    report_errors(const std::vector<std::string>& trace, F construct_component)
    {
        try {
            construct_component();
        } catch (const ContextError&) {
            throw;
        } catch (const std::exception& e) {
            context.set_trace(trace);
            context.error("{}", e.what());
        }
    }
};

} // namespace

void execute(const Program& program, void* result)
{
    VirtualMachine(program).run(result);
}

} // namespace language::bytecode
