#ifndef TRANSLATE_COMPILATIONS_BUDGET_H
#define TRANSLATE_COMPILATIONS_BUDGET_H

#include "translate/options.h"

namespace translate {
struct SASTask;
}

namespace translate::compilations {

/*
  Adds a budget variable with the initial value budget as variable 0 and
  replaces each operator with a positive cost by one copy for each budget
  that suffices for it, which reduces the budget by the cost. Operators whose
  cost exceeds the budget are removed. Throws common::IncompatibleOptionsError
  if a cost is not an integer.
*/
void augment_task_by_budget(
    SASTask& sas_task,
    int budget,
    BudgetCostType cost_type);

} // namespace translate::compilations

#endif
