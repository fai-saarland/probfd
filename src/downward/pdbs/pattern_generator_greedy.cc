#include "downward/pdbs/pattern_generator_greedy.h"

#include "downward/pdbs/pattern_information.h"

#include "downward/abstract_task.h"
#include "downward/state.h"

#include "downward/task_utils/variable_order.h"

#include "downward/utils/math.h"
#include "downward/utils/validation.h"
#include "downward/utils/verbosity.h"

#include <iostream>

using namespace std;

namespace downward::pdbs {
PatternGeneratorGreedy::PatternGeneratorGreedy(
    utils::Verbosity verbosity,
    int max_states)
    : PatternGenerator(verbosity)
    , max_states(max_states)
{
    utils::validate_param_geq("max_pdb_size", max_states, 1);
}

string PatternGeneratorGreedy::name() const
{
    return "greedy pattern generator";
}

PatternInformation
PatternGeneratorGreedy::compute_pattern(const SharedAbstractTask& task)
{
    const auto& variables = get_variables(task);

    Pattern pattern;
    variable_order::VariableOrder order =
        variable_order::create_variable_order_goal_cg_level(
            to_refs(task),
            causal_graph::get_causal_graph(to_refs(task)));

    int size = 1;
    while (true) {
        if (order.done()) break;
        int next_var_id = order.next();
        VariableProxy next_var = variables[next_var_id];
        int next_var_size = next_var.get_domain_size();

        if (!utils::is_product_within_limit(size, next_var_size, max_states))
            break;

        pattern.push_back(next_var_id);
        size *= next_var_size;
    }

    return PatternInformation(to_refs(task), std::move(pattern), log);
}

} // namespace downward::pdbs
