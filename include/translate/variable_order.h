#ifndef TRANSLATE_VARIABLE_ORDER_H
#define TRANSLATE_VARIABLE_ORDER_H

namespace translate {

struct SASTask;

/*
  Orders the variables along the causal graph if reorder_vars is set and
  removes the variables that the goal does not depend on if
  filter_unimportant_vars is set, as find_and_apply_variable_order in
  variable_order.py. If filter_unimportant_ops is set, the operators without
  effects on the remaining variables are removed as well.
*/
void find_and_apply_variable_order(
    SASTask& sas_task,
    bool reorder_vars,
    bool filter_unimportant_vars,
    bool filter_unimportant_ops);

} // namespace translate

#endif
