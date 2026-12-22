#ifndef LANGUAGE_BYTECODE_VIRTUAL_MACHINE_H
#define LANGUAGE_BYTECODE_VIRTUAL_MACHINE_H

#include <any>

namespace language::bytecode {
struct Program;
}

namespace language::bytecode {

/**
 * @brief Executes a program and returns the constructed value.
 *
 * Errors during the execution are reported as a ContextError with the trace
 * of the instruction that caused them.
 */
std::any execute(const Program& program);

} // namespace language::bytecode

#endif
