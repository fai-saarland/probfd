#ifndef LANGUAGE_BYTECODE_PROGRAM_H
#define LANGUAGE_BYTECODE_PROGRAM_H

#include "language/plugins/function_value.h"
#include "language/plugins/value_operations.h"
#include "language/semantics/conversion.h"
#include "language/semantics/type_registry.h"

#include <cstddef>
#include <new>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace language::semantics {
class Type;
} // namespace language::semantics

namespace language::bytecode {

/**
 * @brief A value in the buffer of the virtual machine: its offset in the
 * buffer and the operations of its type.
 */
struct Slot {
    std::size_t offset;
    const plugins::ValueOperations* operations;

    friend bool operator==(const Slot&, const Slot&) = default;
};

/*
  The instructions of the virtual machine. The virtual machine constructs the
  values in a buffer, whose layout is fixed when the program is compiled.
  Every value is constructed by one instruction and destroyed by another one:
  an instruction that consumes values destroys them.

  The body of a lambda is executed in a stack frame of its own, which starts
  at an offset in the buffer that is only known when the lambda is called. The
  offsets of the instructions are relative to the stack frame of the code they
  belong to. The stack frame of the program starts at the offset 0.
*/

/// Copies the constant with the given index into the slot to.
struct PushConstant {
    std::size_t constant;
    std::size_t to;
};

/// Copies a value.
struct Copy {
    Slot from;
    std::size_t to;
};

/// Moves a value. The moved-from value stays alive until it is destroyed.
struct Move {
    Slot from;
    std::size_t to;
};

struct Destroy {
    Slot value;
};

/// Constructs the list of the elements, which are moved into it and
/// destroyed. The elements have the element type of the list.
struct MakeList {
    Slot list;
    std::vector<std::size_t> elements;
};

/// The types of the numbers, to which the arithmetic instructions apply.
enum class NumberType { INT, DOUBLE };

/// Negates the int or the double in place. The negation of the int that
/// represents infinity is the int that represents -infinity, and vice versa.
struct Negate {
    NumberType type;
    Slot value;
};

/// The binary arithmetic operators.
enum class ArithmeticOperator { ADD, SUBTRACT, MULTIPLY, DIVIDE, REMAINDER };

/// Applies the operator to the ints or the doubles left and right, stores the
/// result in left and destroys right. The remainder is only defined for ints.
struct Arithmetic {
    ArithmeticOperator op;
    NumberType type;
    Slot left;
    Slot right;
};

/// Converts a value by the conversion, which the type checker resolved, and
/// destroys it.
struct Convert {
    semantics::Conversion conversion;
    Slot from;
    Slot to;
};

/// Converts a value by a conversion function and destroys it.
struct CallConversion {
    semantics::ConversionFunction function;
    Slot from;
    Slot to;
};

/**
 * @brief Calls the VM function of a feature and destroys the arguments.
 *
 * The arguments are constructed in the order in which they are written. The
 * positions give, for each argument, the index of the feature argument it is
 * passed for. Feature arguments for which no value is passed have no value.
 */
struct Call {
    plugins::VmFunction function;
    std::size_t num_parameters;
    std::vector<std::size_t> argument_positions;
    std::vector<Slot> arguments;
    Slot result;
};

/// Calls a function value with the arguments and destroys both.
struct CallIndirect {
    Slot callee;
    std::vector<Slot> arguments;
    Slot result;
};

/**
 * @brief Calls a lambda and destroys the callee.
 *
 * Establishes the stack frame of the lambda at the offset frame, moves the
 * arguments into the parameters at the given offsets in the stack frame,
 * destroys the arguments and continues with the instruction entry, which is
 * the first instruction of the body of the lambda. The Return of the body
 * constructs the result.
 */
struct CallLambda {
    Slot callee;
    std::vector<Slot> arguments;
    std::vector<std::size_t> parameters;
    std::size_t frame;
    std::size_t entry;
    Slot result;
};

/**
 * @brief Returns from the body of a lambda.
 *
 * Moves the value into the result of the call and destroys it, removes the
 * stack frame of the lambda and continues with the instruction after the call.
 */
struct Return {
    Slot value;
};

/// Destroys the bool condition and continues with the instruction target if
/// it is false.
struct JumpIfFalse {
    Slot condition;
    std::size_t target;
};

/// Continues with the instruction target.
struct Jump {
    std::size_t target;
};

using Instruction = std::variant<
    PushConstant,
    Copy,
    Move,
    Destroy,
    MakeList,
    Negate,
    Arithmetic,
    Convert,
    CallConversion,
    Call,
    CallIndirect,
    CallLambda,
    Return,
    JumpIfFalse,
    Jump>;

/**
 * @brief A value owned by a program, like the value of a literal.
 */
class Constant {
    const plugins::ValueOperations* operations;
    void* data;

public:
    template <typename T>
    explicit Constant(T value)
        : operations(&plugins::get_value_operations<T>())
        , data(::operator new(sizeof(T), std::align_val_t(alignof(T))))
    {
        ::new (data) T(std::move(value));
    }

    // The value with the given index of the enum with the given operations.
    Constant(const plugins::ValueOperations& operations, int enum_index);

    ~Constant();

    Constant(Constant&& other) noexcept;
    Constant& operator=(Constant&& other) noexcept;

    const plugins::ValueOperations& get_operations() const;

    const void* get() const;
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
    std::vector<Constant> constants;

    /// The size and the alignment of the buffer that holds the values.
    std::size_t buffer_size = 0;
    std::size_t buffer_alignment = 1;

    /// The constructed value, which is left in the buffer.
    Slot result{0, nullptr};

    std::vector<std::vector<std::string>> traces;
    std::vector<std::size_t> instruction_traces;
};

} // namespace language::bytecode

#endif
