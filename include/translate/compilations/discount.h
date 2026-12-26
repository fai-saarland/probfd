#ifndef TRANSLATE_COMPILATIONS_DISCOUNT_H
#define TRANSLATE_COMPILATIONS_DISCOUNT_H

#include <vector>

namespace translate {
struct SASEffect;
struct SASTask;
} // namespace translate

namespace translate::common {
class Rational;
} // namespace translate::common

namespace translate::compilations {

/*
  Multiplies the probability of each outcome with the discount factor and
  adds an outcome to each operator that has the goal effects, with the
  remaining probability.
*/
void augment_task_by_discount_factor(
    SASTask& sas_task,
    const common::Rational& discount,
    const std::vector<SASEffect>& goal_effects);

} // namespace translate::compilations

#endif
