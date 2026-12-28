#ifndef LANGUAGE_BYTECODE_VIRTUAL_MACHINE_H
#define LANGUAGE_BYTECODE_VIRTUAL_MACHINE_H

#include "language/bytecode/program.h"

#include <cstddef>
#include <memory>
#include <new>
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
 * value. The type checker ensures the type, so it is not checked again.
 */
template <typename T>
T execute(const Program& program)
{
    alignas(T) std::byte storage[sizeof(T)];
    execute(program, storage);

    T* value = std::launder(reinterpret_cast<T*>(storage));
    T result = std::move(*value);
    std::destroy_at(value);
    return result;
}

} // namespace language::bytecode

#endif
