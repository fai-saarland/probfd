#include "translate/pddl/functions.h"

#include "translate/common/errors.h"

#include <format>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>

using namespace std::string_view_literals;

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
        throw common::UnsupportedError(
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
        arguments | std::views::transform(&TypedObject::to_string) |
            std::views::join_with(", "sv) | std::ranges::to<std::string>(),
        type_name);
}

} // namespace translate::pddl
