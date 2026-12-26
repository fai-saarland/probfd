#include "translate/compilations/discount.h"

#include "translate/common/rational.h"
#include "translate/sas_tasks.h"

#include <utility>
#include <vector>

namespace translate::compilations {

void augment_task_by_discount_factor(
    SASTask& sas_task,
    const common::Rational& discount,
    const std::vector<SASEffect>& goal_effects)
{
    const common::Rational leftover = common::Rational(1) - discount;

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

} // namespace translate::compilations
