#ifndef TRANSLATE_DISCOUNT_COMPILATION_H
#define TRANSLATE_DISCOUNT_COMPILATION_H

#include <vector>

namespace translate {

class Rational;
struct SASEffect;
struct SASTask;

/*
  Multiplies the probability of each outcome with the discount factor and
  adds an outcome to each operator that has the goal effects, with the
  remaining probability.
*/
void augment_task_by_discount_factor(
    SASTask& sas_task,
    const Rational& discount,
    const std::vector<SASEffect>& goal_effects);

} // namespace translate

#endif
