#ifndef TRANSLATE_INSTANTIATION_GREEDY_JOIN_H
#define TRANSLATE_INSTANTIATION_GREEDY_JOIN_H

#include "translate/instantiation/pddl_to_prolog.h"

#include <vector>

namespace translate::instantiation {

/*
  Splits a rule into a chain of rules with at most two conditions. The rule must
  have at least two conditions.
*/
std::vector<Rule>
greedy_join(Rule rule, PredicateNameGenerator& name_generator);

} // namespace translate::instantiation

#endif
