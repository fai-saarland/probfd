#ifndef TRANSLATE_PDDL_TASKS_H
#define TRANSLATE_PDDL_TASKS_H

#include "translate/pddl/actions.h"
#include "translate/pddl/axioms.h"
#include "translate/pddl/conditions.h"
#include "translate/pddl/f_expression.h"
#include "translate/pddl/functions.h"
#include "translate/pddl/pddl_types.h"
#include "translate/pddl/predicates.h"

#include "translate/rational.h"

#include <optional>
#include <ostream>
#include <string>
#include <variant>
#include <vector>

namespace translate::pddl {

enum class Metric { NONE = 0, MINIMIZE = 1, MAXIMIZE = 2 };

// The requirements of a task, like Requirements in tasks.py.
struct Requirements {
    std::vector<std::string> requirements;

    /*
      Throws std::invalid_argument for an unknown requirement. (The Python
      translator fails an assertion.)
    */
    explicit Requirements(std::vector<std::string> requirements);

    // Formats the requirements separated by ', '.
    std::string to_string() const;
};

// An element of the initial state: a true atom or a numeric assignment.
using InitElement = std::variant<AtomPtr, Assign>;

// Formats the element as str() in Python.
std::string to_string(const InitElement& element);

// A PDDL task, like Task in tasks.py.
struct Task {
    std::string domain_name;
    std::string task_name;
    Requirements requirements;
    std::vector<Type> types;
    std::vector<TypedObject> objects;
    std::vector<Predicate> predicates;
    std::vector<Function> functions;
    std::vector<InitElement> init;
    ConditionPtr goal;
    std::optional<Rational> goal_reward;
    std::vector<Action> actions;
    std::vector<Axiom> axioms;
    Metric metric = Metric::NONE;
    std::string metric_fluent;

    // How many axioms add_axiom created so far.
    int axiom_counter = 0;

    /*
      Adds an axiom 'new-axiom@N' with the parameters and condition, and its
      predicate. The reference is valid until the next axiom is added.
    */
    const Axiom&
    add_axiom(std::vector<TypedObject> parameters, ConditionPtr condition);

    void dump(std::ostream& out) const;
};

} // namespace translate::pddl

#endif
