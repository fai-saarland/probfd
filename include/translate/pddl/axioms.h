#ifndef TRANSLATE_PDDL_AXIOMS_H
#define TRANSLATE_PDDL_AXIOMS_H

#include "translate/pddl/conditions.h"
#include "translate/pddl/pddl_types.h"

#include <ostream>
#include <string>
#include <vector>

namespace translate::pddl {

// A derived predicate with its condition, like Axiom in axioms.py.
struct Axiom {
    std::string name;
    std::vector<TypedObject> parameters;

    /*
      How many of the parameters are external, as for actions. It always
      equals the arity of the derived predicate.
    */
    int num_external_parameters;

    ConditionPtr condition;

    // The types of the parameters and of all quantified variables.
    TypeMap type_map;

    /*
      Gives quantified variables names that differ from all others, and
      collects the types of all variables in the type map.
    */
    Axiom(
        std::string name,
        std::vector<TypedObject> parameters,
        int num_external_parameters,
        ConditionPtr condition);

    void dump(std::ostream& out) const;

private:
    void uniquify_variables();
};

// A ground axiom, like PropositionalAxiom in axioms.py.
struct PropositionalAxiom {
    std::string name;
    std::vector<LiteralPtr> condition;
    LiteralPtr effect;

    void dump(std::ostream& out) const;

    /*
      Orders axioms by name, condition and effect, as the key of
      PropositionalAxiom does in Python: the conditions are compared at the
      first part where they differ, and the effects only if the conditions
      are equal.
    */
    friend bool
    operator<(const PropositionalAxiom& left, const PropositionalAxiom& right);
};

} // namespace translate::pddl

#endif
