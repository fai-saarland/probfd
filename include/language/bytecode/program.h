#ifndef LANGUAGE_BYTECODE_PROGRAM_H
#define LANGUAGE_BYTECODE_PROGRAM_H

#include "language/plugins/function_value.h"

#include <any>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace language::plugins {
class Type;
} // namespace language::plugins

namespace language::bytecode {

/**
 * @brief The operations of the virtual machine.
 *
 * The virtual machine evaluates a program on a stack of values. The comment of
 * each operation describes the meaning of the operand of the instruction.
 */
enum class OpCode : std::uint8_t {
    /// Pushes the constant with the index given by the operand.
    PUSH_CONSTANT,
    /// Pushes the value of the local variable in the slot given by the
    /// operand.
    LOAD_LOCAL,
    /// Pops a value and stores it in the local variable slot given by the
    /// operand.
    STORE_LOCAL,
    /// Destroys the value in the local variable slot given by the operand.
    CLEAR_LOCAL,
    /// Pops as many values as given by the operand and pushes the list of
    /// them, in the order in which they were pushed.
    MAKE_LIST,
    /// Pops an int and pushes its negation. The operand is unused.
    NEGATE,
    /// Pops a value, converts it with the conversion given by the operand,
    /// and pushes the result.
    CONVERT,
    /// Pops the arguments of the call given by the operand, constructs the
    /// feature of the call from them, and pushes the result.
    CALL,
    /// Pops as many arguments as given by the operand and then the function
    /// value that was pushed before them, calls the function value with the
    /// arguments, and pushes the result.
    CALL_INDIRECT,
    /// Pops a bool and continues with the instruction given by the operand if
    /// it is false.
    JUMP_IF_FALSE,
    /// Continues with the instruction given by the operand.
    JUMP
};

struct Instruction {
    OpCode op_code;
    std::size_t operand;
};

/// A conversion of a value from one type into another.
struct Conversion {
    const plugins::Type* from_type;
    const plugins::Type* to_type;
};

/**
 * @brief A call of a feature, which calls the VM function of the feature.
 *
 * The arguments of the call are pushed in the order in which they are
 * constructed. The positions give, for each pushed argument, the index of the
 * feature argument it is passed for. Feature arguments for which no value is
 * passed are left empty.
 */
struct Call {
    plugins::VmFunction function;
    std::size_t num_parameters;
    std::vector<std::size_t> argument_positions;
};

/**
 * @brief A compiled feature expression.
 *
 * Besides the instructions and the data they refer to, the program stores a
 * trace for every instruction. The trace describes the part of the feature
 * expression the instruction was emitted for, and is used to report errors
 * during the execution.
 */
struct Program {
    std::vector<Instruction> instructions;
    std::vector<std::any> constants;
    std::vector<Conversion> conversions;
    std::vector<Call> calls;
    std::size_t num_local_slots = 0;

    std::vector<std::vector<std::string>> traces;
    std::vector<std::size_t> instruction_traces;
};

} // namespace language::bytecode

#endif
