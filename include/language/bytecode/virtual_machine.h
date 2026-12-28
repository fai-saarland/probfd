#ifndef LANGUAGE_BYTECODE_VIRTUAL_MACHINE_H
#define LANGUAGE_BYTECODE_VIRTUAL_MACHINE_H

#include "language/bytecode/program.h"

#include <cstddef>
#include <format>
#include <memory>
#include <new>
#include <stdexcept>
#include <typeinfo>
#include <utility>

namespace language::bytecode {

/**
 * @brief Executes a program and moves the constructed value into the storage
 * result, which must fit a value of the type of program.result.
 *
 * Errors during the execution are reported as a ContextError with the trace
 * of the instruction that caused them.
 */
void execute(const Program& program, void* result);

/**
 * @brief Executes a program that constructs a value of type T and returns the
 * value.
 *
 * Throws std::invalid_argument if the program constructs a value of another
 * type.
 */
template <typename T>
T execute(const Program& program)
{
    // There are only one operations for each type, so the program constructs
    // a T exactly if its result has the operations of T.
    if (program.result.operations != &plugins::get_value_operations<T>()) {
        throw std::invalid_argument(
            std::format(
                "The program does not construct a value of type {}.",
                typeid(T).name()));
    }

    alignas(T) std::byte storage[sizeof(T)];
    execute(program, storage);

    T* value = std::launder(reinterpret_cast<T*>(storage));
    T result = std::move(*value);
    std::destroy_at(value);
    return result;
}

} // namespace language::bytecode

#endif
