#ifndef TRANSLATE_PDDL_ACTIONS_H
#define TRANSLATE_PDDL_ACTIONS_H

#include "translate/pddl/conditions.h"
#include "translate/pddl/effects.h"
#include "translate/pddl/f_expression.h"
#include "translate/pddl/pddl_types.h"

#include "translate/rational.h"

#include <optional>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

namespace translate::pddl {

// A ground effect: its condition and its literal.
using PropositionalEffect = std::pair<std::vector<LiteralPtr>, LiteralPtr>;

struct DeterminizedAction;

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

    /*
      The outcomes as deterministic actions, named 'name_outcome_i' for the
      outcome i.
    */
    std::vector<DeterminizedAction> determinize() const;

private:
    void uniquify_variables();
};

// An outcome of an action, like DeterminizedAction in actions.py.
struct DeterminizedAction {
    std::string name;
    std::vector<TypedObject> parameters;
    int num_external_parameters;
    ConditionPtr precondition;
    std::vector<Effect> effects;
    std::optional<Increase> weight;

    // The types of the parameters and of all quantified variables.
    TypeMap type_map;

    /*
      Gives quantified variables names that differ from all others, and
      collects the types of all variables in the type map.
    */
    DeterminizedAction(
        std::string name,
        std::vector<TypedObject> parameters,
        int num_external_parameters,
        ConditionPtr precondition,
        std::vector<Effect> effects,
        std::optional<Increase> weight);
};

// A ground action, like PropositionalAction in actions.py.
struct PropositionalAction {
    // The add and delete effects of an outcome.
    struct StripsOutcome {
        Rational probability;
        std::vector<PropositionalEffect> add_effects;

        // The delete effects, whose literals are the deleted atoms.
        std::vector<PropositionalEffect> del_effects;
    };

    std::string name;
    std::vector<LiteralPtr> precondition;
    std::vector<StripsOutcome> strips_outcomes;
    Rational weight;

    /*
      Splits the effects of each outcome into add and delete effects. A
      delete effect is dropped if the outcome adds the atom under the same
      condition.
    */
    PropositionalAction(
        std::string name,
        std::vector<LiteralPtr> precondition,
        std::vector<std::pair<Rational, std::vector<PropositionalEffect>>>
            outcomes,
        Rational weight);

    void dump(std::ostream& out) const;
};

} // namespace translate::pddl

#endif
