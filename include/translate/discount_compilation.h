#ifndef TRANSLATE_DISCOUNT_COMPILATION_H
#define TRANSLATE_DISCOUNT_COMPILATION_H

namespace translate {

class Rational;
struct SASTask;

/*
  Multiplies the probability of each outcome with the discount factor and
  adds an outcome to each operator that reaches the goal with the remaining
  probability, as augment_task_by_discount_factor in
  discount_compilation.py.
*/
void augment_task_by_discount_factor(
    SASTask& sas_task,
    const Rational& discount);

} // namespace translate

#endif
