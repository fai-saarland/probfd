#include "translate/pddl/predicates.h"

#include <format>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>

using namespace std::string_view_literals;

namespace translate::pddl {

Predicate::Predicate(std::string name, std::vector<TypedObject> arguments)
    : name(std::move(name))
    , arguments(std::move(arguments))
{
}

std::string Predicate::to_string() const
{
    return std::format(
        "{}({})",
        name,
        arguments | std::views::transform(&TypedObject::to_string) |
            std::views::join_with(", "sv) | std::ranges::to<std::string>());
}

int Predicate::get_arity() const
{
    return static_cast<int>(arguments.size());
}

} // namespace translate::pddl
