#ifndef TRANSLATE_COMPILATIONS_GOAL_EFFECTS_H
#define TRANSLATE_COMPILATIONS_GOAL_EFFECTS_H

#include <vector>

namespace translate {
struct SASEffect;
struct SASTask;
} // namespace translate

namespace translate::compilations {

/*
  Returns effects that reach the goal of the task, for the give-up operator
  and the discount compilation. These are the goal facts if the goal has no
  derived variable. An effect on a derived variable is lost, since the
  axioms determine its value. In that case, this adds the variable given-up
  and the derived variable goal-reached, which holds if the goal holds or
  given-up is true, makes goal-reached the goal and returns the effect that
  sets given-up.
*/
std::vector<SASEffect> make_goal_effects(SASTask& sas_task);

} // namespace translate::compilations

#endif
