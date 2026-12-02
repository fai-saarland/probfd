#include "probfd/occupation_measures/pho_constraint_generator.h"

#include "probfd/pdbs/pattern_collection_generator.h"
#include "probfd/pdbs/pattern_collection_information.h"
#include "probfd/pdbs/probability_aware_pattern_database.h"

#include "probfd/task_utils/task_properties.h"

#include "downward/utils/collections.h"

#include "downward/lp/lp_solver.h"
#include "probfd/pdbs/projection_state_space.h"
#include "probfd/pdbs/saturation.h"
#include "probfd/probabilistic_operator_space.h"

#include <iterator>
#include <set>
#include <utility>
#include <vector>

using namespace probfd::pdbs;
using namespace downward;

namespace probfd::occupation_measures {

using namespace pdbs;

PHOConstraintGenerator::PHOConstraintGenerator(
    PPDBCollection pdbs,
    bool use_saturated_costs)
    : pdbs_(std::move(pdbs))
    , use_saturated_costs(use_saturated_costs)
    , constraint_offset(0)
{
}

void PHOConstraintGenerator::initialize_constraints(
    const SharedProbabilisticTask& task,
    lp::LinearProgram& lp)
{
    const auto& operators = get_operators(task);
    const auto& cost_function = get_cost_function(task);

    const double lp_infinity = lp.get_infinity();

    auto& lp_constraints = lp.get_constraints();
    constraint_offset = lp_constraints.size();

    std::vector<std::set<int>> affected_vars;
    affected_vars.reserve(operators.size());

    for (const ProbabilisticOperatorProxy op : operators) {
        auto& var_set = affected_vars.emplace_back();
        task_properties::get_affected_vars(
            op,
            std::inserter(var_set, var_set.begin()));
    }

    std::vector<value_t> operator_costs(operators.size());

    for (const ProbabilisticOperatorProxy op : operators) {
        operator_costs[op.get_id()] =
            cost_function.get_operator_cost(op.get_id());
    }

    for (const auto [i, pdb] : std::views::enumerate(pdbs_)) {
        auto& pdb_constraint = lp_constraints.emplace_back_with_name(
            std::format("pho_{}", i),
            0.0,
            lp_infinity);

        if (use_saturated_costs) {
            ProjectionStateSpace state_space(
                task,
                pdb->ranking_function,
                false);
            compute_saturated_costs(
                state_space,
                pdb->value_table,
                operator_costs);
        }

        for (const ProbabilisticOperatorProxy op : operators) {
            const int op_id = op.get_id();
            const auto cost = operator_costs[op.get_id()];
            const bool affects_pdb = utils::have_common_element(
                pdb->get_pattern(),
                affected_vars[op_id]);

            pdb_constraint.insert(op_id, affects_pdb ? cost : 0.0);
        }
    }
}

void PHOConstraintGenerator::update_constraints(
    const State& state,
    lp::LPSolver& solver)
{
    for (std::size_t i = 0; i != pdbs_.size(); ++i) {
        solver.set_constraint_lower_bound(
            constraint_offset + i,
            pdbs_[i]->lookup_estimate(state));
    }
}

void PHOConstraintGenerator::reset_constraints(const State&, lp::LPSolver&)
{
    // No need to reset, constraints are overwritten in the next iteration
}

PHOConstraintGeneratorFactory::PHOConstraintGeneratorFactory(
    std::shared_ptr<pdbs::PatternCollectionGenerator> generator,
    bool use_saturated_costs)
    : generator_(std::move(generator))
    , use_saturated_costs(use_saturated_costs)
{
}

std::unique_ptr<ConstraintGenerator>
PHOConstraintGeneratorFactory::construct_constraint_generator(
    const SharedProbabilisticTask& task)
{
    auto r = generator_->generate(task);
    return std::make_unique<PHOConstraintGenerator>(
        r.get_pdbs(),
        use_saturated_costs);
}

} // namespace probfd::occupation_measures
