#ifndef TRANSLATE_NORMALIZE_H
#define TRANSLATE_NORMALIZE_H

#include "translate/pddl/tasks.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace translate {

// The names of the objects of each type, including those of subtypes.
using ObjectsByType = std::unordered_map<std::string, std::vector<std::string>>;

/*
  The objects of each type, in the order of the objects, as
  get_objects_by_type in normalize.py. Throws SystemExit if an object has an
  undeclared type. (The Python translator fails with a KeyError.)
*/
ObjectsByType get_objects_by_type(
    const std::vector<pddl::TypedObject>& typed_objects,
    const std::vector<pddl::Type>& types);

/*
  Normalizes the conditions of the task, as normalize in normalize.py: removes
  universal quantifiers (by enumerating the objects in preconditions and the
  goal if enumerate_forall is set, and by new axioms otherwise), replaces a
  complicated goal by an axiom, splits disjunctions into copies of their
  owners and turns existential quantifiers into parameters. Throws
  SystemExit if a derived predicate occurs in the initial state or in an
  effect.

  Unlike the Python translator, which fails here, an effect whose condition
  is a disjunction is replaced by one copy for each part of the disjunction.
*/
void normalize(pddl::Task& task, bool enumerate_forall);

} // namespace translate

#endif
