#include "translate/pddl/predicates.h"

#include "translate/join.h"

#include <format>
#include <utility>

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
        join(arguments, ", ", &TypedObject::to_string));
}

int Predicate::get_arity() const
{
    return static_cast<int>(arguments.size());
}

} // namespace translate::pddl
