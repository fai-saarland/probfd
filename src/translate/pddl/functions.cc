#include "translate/pddl/functions.h"

#include "translate/join.h"
#include "translate/system_exit.h"

#include <format>
#include <utility>

namespace translate::pddl {

Function::Function(
    std::string name,
    std::vector<TypedObject> arguments,
    std::string type_name)
    : name(std::move(name))
    , arguments(std::move(arguments))
    , type_name(std::move(type_name))
{
    if (this->type_name != "number") {
        throw SystemExit(
            std::format(
                "Error: object fluents not supported\n"
                "(function {} has type {})",
                this->name,
                this->type_name));
    }
}

std::string Function::to_string() const
{
    // The type is never empty, since it is 'number'.
    return std::format(
        "{}({}): {}",
        name,
        join(arguments, ", ", &TypedObject::to_string),
        type_name);
}

} // namespace translate::pddl
