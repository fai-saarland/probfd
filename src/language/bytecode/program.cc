#include "language/bytecode/program.h"

#include <utility>

namespace language::bytecode {

Constant::~Constant()
{
    if (data) {
        operations->destroy(data);
        ::operator delete(data, std::align_val_t(operations->alignment));
    }
}

Constant::Constant(Constant&& other) noexcept
    : operations(other.operations)
    , data(std::exchange(other.data, nullptr))
{
}

Constant& Constant::operator=(Constant&& other) noexcept
{
    std::swap(operations, other.operations);
    std::swap(data, other.data);
    return *this;
}

const plugins::ValueOperations& Constant::get_operations() const
{
    return *operations;
}

const void* Constant::get() const
{
    return data;
}

} // namespace language::bytecode
