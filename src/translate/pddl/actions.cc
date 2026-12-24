#include "translate/pddl/actions.h"

#include "translate/join.h"

#include <cassert>
#include <format>
#include <utility>

namespace translate::pddl {

Action::Action(
    std::string name,
    std::vector<TypedObject> parameters,
    int num_external_parameters,
    ConditionPtr precondition,
    std::vector<Outcome> outcomes,
    std::optional<Increase> weight)
    : name(std::move(name))
    , parameters(std::move(parameters))
    , num_external_parameters(num_external_parameters)
    , precondition(std::move(precondition))
    , outcomes(std::move(outcomes))
    , weight(std::move(weight))
{
    assert(
        0 <= num_external_parameters &&
        num_external_parameters <= static_cast<int>(this->parameters.size()));
    uniquify_variables();
}

void Action::dump(std::ostream& out) const
{
    out << std::format(
        "{}({})\n",
        name,
        join(parameters, ", ", &TypedObject::to_string));
    out << "Precondition:\n";
    precondition->dump(out);
    out << "Outcomes:\n";
    for (const Outcome& outcome : outcomes) {
        out << std::format(
            "  Probability: {}\n",
            outcome.probability.to_string());
        for (const Effect& effect : outcome.effects) {
            effect.dump(out, "    ");
        }
    }
    out << "Weight:\n";
    if (weight) {
        weight->dump(out);
    } else {
        out << "  None\n";
    }
}

void Action::uniquify_variables()
{
    type_map.clear();
    for (const TypedObject& parameter : parameters) {
        type_map.insert_or_assign(parameter.name, parameter.type_name);
    }
    precondition = precondition->uniquify_variables(type_map);
    for (Outcome& outcome : outcomes) {
        for (Effect& effect : outcome.effects) {
            effect.uniquify_variables(type_map);
        }
    }
}

} // namespace translate::pddl
