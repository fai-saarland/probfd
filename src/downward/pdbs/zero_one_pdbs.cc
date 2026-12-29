#include "downward/pdbs/zero_one_pdbs.h"

#include "downward/pdbs/pattern_database.h"

#include "downward/abstract_task.h"
#include "downward/classical_operator_space.h"
#include "downward/operator_cost_function.h"
#include "downward/operator_cost_function_fwd.h"
#include "downward/state.h"

#include "downward/utils/log_proxy.h"

#include <iostream>
#include <limits>
#include <memory>
#include <vector>

using namespace std;

namespace downward::pdbs {
ZeroOnePDBs::ZeroOnePDBs(
    const AbstractTaskTuple& task,
    const PatternCollection& patterns)
{
    const auto& [operators, cost_function] =
        slice<ClassicalOperatorSpace&, OperatorIntCostFunction&>(task);

    vector<int> remaining_operator_costs;

    remaining_operator_costs.reserve(operators.size());
    for (OperatorProxy op : operators)
        remaining_operator_costs.push_back(
            cost_function.get_operator_cost(op.get_id()));

    pattern_databases.reserve(patterns.size());
    for (const Pattern& pattern : patterns) {
        shared_ptr<PatternDatabase> pdb = make_shared<PatternDatabase>(
            task,
            pattern,
            remaining_operator_costs);

        /* Set cost of relevant operators to 0 for further iterations
           (action cost partitioning). */
        for (OperatorProxy op : operators) {
            if (pdb->is_operator_relevant(op))
                remaining_operator_costs[op.get_id()] = 0;
        }

        pattern_databases.push_back(pdb);
    }
}

int ZeroOnePDBs::get_value(const State& state) const
{
    /*
      Because we use cost partitioning, we can simply add up all
      heuristic values of all patterns in the pattern collection.
    */
    state.unpack();
    int h_val = 0;
    for (const shared_ptr<PatternDatabase>& pdb : pattern_databases) {
        int pdb_value = pdb->get_value(state.get_unpacked_values());
        if (pdb_value == numeric_limits<int>::max())
            return numeric_limits<int>::max();
        h_val += pdb_value;
    }
    return h_val;
}

double ZeroOnePDBs::compute_approx_mean_finite_h() const
{
    double approx_mean_finite_h = 0;
    for (const shared_ptr<PatternDatabase>& pdb : pattern_databases) {
        approx_mean_finite_h += pdb->compute_mean_finite_h();
    }
    return approx_mean_finite_h;
}

void ZeroOnePDBs::dump(utils::LogProxy& log) const
{
    if (log.is_at_least_debug()) {
        for (const shared_ptr<PatternDatabase>& pdb : pattern_databases) {
            log.println("{}", pdb->get_pattern());
        }
    }
}
} // namespace downward::pdbs
