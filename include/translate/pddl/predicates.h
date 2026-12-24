#ifndef TRANSLATE_PDDL_PREDICATES_H
#define TRANSLATE_PDDL_PREDICATES_H

#include "translate/pddl/pddl_types.h"

#include <string>
#include <vector>

namespace translate::pddl {

// A predicate of the domain, like Predicate in predicates.py.
struct Predicate {
    std::string name;
    std::vector<TypedObject> arguments;

    Predicate(std::string name, std::vector<TypedObject> arguments);

    // Formats the predicate as 'name(?x: type, ...)', as str() in Python.
    std::string to_string() const;

    int get_arity() const;
};

} // namespace translate::pddl

#endif
