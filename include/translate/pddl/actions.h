#ifndef TRANSLATE_PDDL_ACTIONS_H
#define TRANSLATE_PDDL_ACTIONS_H

#include "translate/pddl/conditions.h"
#include "translate/pddl/effects.h"
#include "translate/pddl/f_expression.h"
#include "translate/pddl/pddl_types.h"

#include <optional>
#include <ostream>
#include <string>
#include <vector>

namespace translate::pddl {

// A probabilistic action schema, like Action in actions.py.
struct Action {
    std::string name;
    std::vector<TypedObject> parameters;

    /*
      How many of the parameters are external, i.e., part of the name of the
      grounded action. Usually all parameters are external, but compiling
      away existential quantifiers in conditions creates invisible ones.
    */
    int num_external_parameters;

    ConditionPtr precondition;
    std::vector<Outcome> outcomes;

    // The cost or reward of the action, if it has one.
    std::optional<Increase> weight;

    // The types of the parameters and of all quantified variables.
    TypeMap type_map;

    /*
      Gives quantified variables names that differ from all others, and
      collects the types of all variables in the type map.
    */
    Action(
        std::string name,
        std::vector<TypedObject> parameters,
        int num_external_parameters,
        ConditionPtr precondition,
        std::vector<Outcome> outcomes,
        std::optional<Increase> weight);

    void dump(std::ostream& out) const;

private:
    void uniquify_variables();
};

} // namespace translate::pddl

#endif
