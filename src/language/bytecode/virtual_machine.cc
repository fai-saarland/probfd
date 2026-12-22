#include "language/bytecode/virtual_machine.h"

#include "language/bytecode/program.h"

#include "language/context.h"

#include "language/plugins/function_value.h"
#include "language/plugins/options.h"
#include "language/plugins/plugin.h"
#include "language/plugins/types.h"

#include <cassert>
#include <exception>
#include <format>
#include <iterator>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace language::bytecode {

namespace {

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
    const Program& program;
    ExecutionContext context;
    std::vector<std::any> stack;
    std::vector<std::any> locals;

public:
    explicit VirtualMachine(const Program& program)
        : program(program)
        , locals(program.num_local_slots)
    {
    }

    std::any run()
    {
        for (std::size_t i = 0; i != program.instructions.size(); ++i) {
            execute_instruction(i);
        }

        assert(stack.size() == 1);
        return std::move(stack.back());
    }

private:
    const std::vector<std::string>& get_trace(std::size_t instruction) const
    {
        return program.traces[program.instruction_traces[instruction]];
    }

    std::any pop()
    {
        assert(!stack.empty());
        std::any value = std::move(stack.back());
        stack.pop_back();
        return value;
    }

    void execute_instruction(std::size_t instruction)
    {
        const auto& [op_code, operand] = program.instructions[instruction];

        switch (op_code) {
        case OpCode::PUSH_CONSTANT:
            stack.push_back(program.constants[operand]);
            break;
        case OpCode::LOAD_LOCAL: stack.push_back(locals[operand]); break;
        case OpCode::STORE_LOCAL: locals[operand] = pop(); break;
        case OpCode::CLEAR_LOCAL: locals[operand].reset(); break;
        case OpCode::MAKE_LIST: make_list(operand); break;
        case OpCode::NEGATE:
            stack.back() = -std::any_cast<int>(stack.back());
            break;
        case OpCode::CONVERT: convert(instruction, operand); break;
        case OpCode::CALL: call(instruction, operand); break;
        case OpCode::CALL_INDIRECT: call_indirect(instruction, operand); break;
        }
    }

    void make_list(std::size_t num_elements)
    {
        assert(stack.size() >= num_elements);
        const auto first = std::prev(stack.end(), num_elements);

        std::vector<std::any> list(
            std::make_move_iterator(first),
            std::make_move_iterator(stack.end()));

        stack.erase(first, stack.end());
        stack.emplace_back(std::move(list));
    }

    void convert(std::size_t instruction, std::size_t index)
    {
        const Conversion& conversion = program.conversions[index];

        context.set_trace(get_trace(instruction));
        stack.back() = plugins::convert(
            stack.back(),
            *conversion.from_type,
            *conversion.to_type,
            context);
        context.clear_trace();
    }

    void call(std::size_t instruction, std::size_t index)
    {
        const Call& call = program.calls[index];
        const std::vector<plugins::ArgumentInfo>& argument_infos =
            call.feature->get_arguments();

        const std::size_t num_arguments = call.argument_positions.size();
        assert(stack.size() >= num_arguments);
        const auto first = std::prev(stack.end(), num_arguments);

        std::vector<std::any> values(argument_infos.size());
        for (std::size_t i = 0; i != num_arguments; ++i) {
            values[call.argument_positions[i]] = std::move(first[i]);
        }

        stack.erase(first, stack.end());

        construct(*call.feature, std::move(values), get_trace(instruction));
    }

    void call_indirect(std::size_t instruction, std::size_t num_arguments)
    {
        assert(stack.size() >= num_arguments + 1);
        const auto first = std::prev(stack.end(), num_arguments);
        const auto callee = std::prev(first);

        const auto& function =
            std::any_cast<const plugins::FunctionValue&>(*callee);

        // The feature is only known now, so its block is added to the trace
        // of the instruction.
        std::vector<std::string> trace = get_trace(instruction);
        trace.push_back(std::format("Constructing feature '{}'", function.key));

        // The function moves the arguments out of the stack.
        std::any result = report_errors(trace, [&] {
            return function.function(std::span<std::any>(first, stack.end()));
        });

        stack.erase(callee, stack.end());
        stack.push_back(std::move(result));
    }

    void construct(
        const plugins::Feature& feature,
        std::vector<std::any> values,
        const std::vector<std::string>& trace)
    {
        const plugins::Options opts(feature.get_arguments(), std::move(values));
        stack.push_back(
            report_errors(trace, [&] { return feature.construct(opts); }));
    }

    /*
      Returns the component that construct_component constructs. The
      constructors of the components report invalid arguments by throwing an
      exception. Report it with the trace of the call, so that the error
      message shows the trace to the feature.
    */
    template <typename F>
    std::any
    report_errors(const std::vector<std::string>& trace, F construct_component)
    {
        try {
            return construct_component();
        } catch (const ContextError&) {
            throw;
        } catch (const std::exception& e) {
            context.set_trace(trace);
            context.error("{}", e.what());
        }
    }
};

} // namespace

std::any execute(const Program& program)
{
    return VirtualMachine(program).run();
}

} // namespace language::bytecode
