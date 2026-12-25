#ifndef TRANSLATE_COMPILATIONS_DISCOUNT_H
#define TRANSLATE_COMPILATIONS_DISCOUNT_H

#include <vector>

namespace translate {
class Rational;
struct SASEffect;
struct SASTask;
} // namespace translate

namespace translate::compilations {

/*
  Multiplies the probability of each outcome with the discount factor and
  adds an outcome to each operator that has the goal effects, with the
  remaining probability.
*/
void augment_task_by_discount_factor(
    SASTask& sas_task,
    const Rational& discount,
    const std::vector<SASEffect>& goal_effects);

} // namespace translate::compilations

#endif
