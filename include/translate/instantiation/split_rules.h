#ifndef TRANSLATE_INSTANTIATION_SPLIT_RULES_H
#define TRANSLATE_INSTANTIATION_SPLIT_RULES_H

#include "translate/instantiation/pddl_to_prolog.h"

#include <vector>

namespace translate::instantiation {

/*
  Splits a rule whose conditions fall into different connected components,
  where two conditions are connected if they share a variable, into one rule
  for each component and a rule that combines them, and splits these into
  binary joins.
*/
std::vector<Rule> split_rule(Rule rule, PredicateNameGenerator& name_generator);

} // namespace translate::instantiation

#endif
