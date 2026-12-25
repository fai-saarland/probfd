#ifndef TRANSLATE_BUDGET_COMPILATION_H
#define TRANSLATE_BUDGET_COMPILATION_H

#include "translate/options.h"

namespace translate {

struct SASTask;

/*
  Adds a budget variable with the initial value budget as variable 0 and
  replaces each operator with a positive cost by one copy for each budget
  that suffices for it, which reduces the budget by the cost, as
  augment_task_by_budget in budget_compilation.py. Operators whose cost
  exceeds the budget are removed. Throws TranslateError if a cost is not an
  integer.
*/
void augment_task_by_budget(
    SASTask& sas_task,
    int budget,
    BudgetCostType cost_type);

} // namespace translate

#endif
