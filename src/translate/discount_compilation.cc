#include "translate/discount_compilation.h"

#include "translate/rational.h"
#include "translate/sas_tasks.h"

#include <utility>
#include <vector>

namespace translate {

void augment_task_by_discount_factor(
    SASTask& sas_task,
    const Rational& discount)
{
    const Rational leftover = Rational(1) - discount;
    std::vector<SASEffect> goal_effects;
    for (const VarValPair& fact : sas_task.goal.pairs) {
        goal_effects.push_back({fact, {}});
    }

    for (SASOperator& op : sas_task.operators) {
        std::vector<SASOutcome> outcomes;
        outcomes.reserve(op.outcomes.size() + 1);
        for (const SASOutcome& outcome : op.outcomes) {
            outcomes.emplace_back(
                outcome.probability * discount,
                outcome.cond_eff);
        }
        outcomes.emplace_back(leftover, goal_effects);
        op.outcomes = std::move(outcomes);
    }
}

} // namespace translate
