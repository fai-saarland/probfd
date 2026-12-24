#include "translate/pddl/axioms.h"

#include "translate/join.h"

#include <cassert>
#include <format>
#include <span>
#include <utility>

namespace translate::pddl {

Axiom::Axiom(
    std::string name,
    std::vector<TypedObject> parameters,
    int num_external_parameters,
    ConditionPtr condition)
    : name(std::move(name))
    , parameters(std::move(parameters))
    , num_external_parameters(num_external_parameters)
    , condition(std::move(condition))
{
    assert(
        0 <= num_external_parameters &&
        num_external_parameters <= static_cast<int>(this->parameters.size()));
    uniquify_variables();
}

void Axiom::dump(std::ostream& out) const
{
    const std::span external_parameters(
        parameters.data(),
        static_cast<std::size_t>(num_external_parameters));
    out << std::format(
        "Axiom {}({})\n",
        name,
        join(external_parameters, ", ", &TypedObject::to_string));
    condition->dump(out);
}

void Axiom::uniquify_variables()
{
    type_map.clear();
    for (const TypedObject& parameter : parameters) {
        type_map.insert_or_assign(parameter.name, parameter.type_name);
    }
    condition = condition->uniquify_variables(type_map);
}

} // namespace translate::pddl
