#ifndef TRANSLATE_PDDL_FUNCTIONS_H
#define TRANSLATE_PDDL_FUNCTIONS_H

#include "translate/pddl/pddl_types.h"

#include <string>
#include <vector>

namespace translate::pddl {

// A numeric function of the domain, like Function in functions.py.
struct Function {
    std::string name;
    std::vector<TypedObject> arguments;
    std::string type_name;

    // Throws SystemExit if the type is not 'number'.
    Function(
        std::string name,
        std::vector<TypedObject> arguments,
        std::string type_name);

    // Formats the function as 'name(?x: type, ...): number'.
    std::string to_string() const;
};

} // namespace translate::pddl

#endif
