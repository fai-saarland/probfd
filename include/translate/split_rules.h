#ifndef TRANSLATE_SPLIT_RULES_H
#define TRANSLATE_SPLIT_RULES_H

#include "translate/pddl_to_prolog.h"

#include <vector>

namespace translate {

/*
  Splits a rule whose conditions fall into different connected components,
  where two conditions are connected if they share a variable, into one rule
  for each component and a rule that combines them, and splits these into
  binary joins, as split_rule in split_rules.py.
*/
std::vector<Rule> split_rule(Rule rule, PredicateNameGenerator& name_generator);

/*
  Splits a rule into a chain of rules with at most two conditions, as
  greedy_join in greedy_join.py. The rule must have at least two conditions.
*/
std::vector<Rule>
greedy_join(Rule rule, PredicateNameGenerator& name_generator);

} // namespace translate

#endif
