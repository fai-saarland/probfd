#include "probfd/occupation_measures/roc_constraint_generator.h"

#include "probfd/occupation_measures/utils.h"

#include "probfd/task_utils/task_properties.h"

#include "probfd/probabilistic_operator_space.h"
#include "probfd/probabilistic_task.h"
#include "probfd/termination_costs.h"
#include "probfd/value_type.h"

#include "downward/algorithms/named_vector.h"

#include "downward/lp/lp_solver.h"

#include "downward/task_utils/task_properties.h"

#include "downward/utils/timer.h"

#include "downward/state.h"
#include "probfd/pmf.h"

#include <cassert>
#include <memory>

using namespace downward;

namespace probfd::occupation_measures {

void ROCConstraintGenerator::initialize_constraints(
    const SharedProbabilisticTask& task,
    lp::LinearProgram& lp)
{
    const auto& variables = get_variables(task);
    const auto& axioms = get_axioms(task);
    const auto& operators = get_operators(task);
    const auto& goals = get_goal(task);
    const auto& term_costs = get_termination_costs(task);

    if (const value_t term_cost = term_costs.get_non_goal_termination_cost();
        term_cost != INFINITE_VALUE && term_cost != 1_vt) {
        throw utils::UnsupportedError(
            "Termination costs beyond 1 (MaxProb) and +infinity (SSP) "
            "currently unsupported in hroc implementation.");
    }

    const bool maxprob = term_costs.get_non_goal_termination_cost() == 1_vt;

    ::task_properties::verify_no_axioms(axioms);
    task_properties::verify_no_conditional_effects(operators);

    const utils::Timer timer;

    // Construct LP...
    const std::size_t num_variables = variables.size();

    const double inf = lp.get_infinity();

    // Set up net change constraint offsets, one constraint per fact
    ncc_offsets_.reserve(num_variables);

    auto& lp_variables = lp.get_variables();
    auto& constraints = lp.get_constraints();

    const std::size_t num_constraints = constraints.size();

    std::size_t offset = 0;
    for (const VariableProxy variable : variables) {
        ncc_offsets_.push_back(offset + num_constraints);
        offset += variable.get_domain_size();
    }

    const std::size_t num_facts = offset;

    constraints.reserve(num_constraints + num_facts);

    for (const VariableProxy variable : variables) {
        for (int d = 0; d != variable.get_domain_size(); ++d) {
            constraints.emplace_back_with_name(
                std::format("ncc_{}_{}", variable.get_id(), d),
                lp::LPConstraint(0.0, inf));
        }
    }

    const auto flow_var_id = lp_variables.size();

    assert(flow_var_id >= operators.size());

    // Insert flow absorption variable into goal fact constraints
    if (maxprob) {
        lp_variables.emplace_back_with_name("sink", 0, 1, -1);
    } else {
        lp_variables.emplace_back_with_name("sink", 1, 1, 0);
    }

    for (const auto [var, value] : goals) {
        constraints[ncc_offsets_[var] + value].insert(flow_var_id, -1);
    }

    PMF<FactPair> ap_sp_probs;
    PMF<FactPair> ac_probs;

    for (const ProbabilisticOperatorProxy op : operators) {
        const auto op_id = op.get_id();
        const ProbabilisticOutcomesProxy outcomes = op.get_outcomes();

        assert(outcomes.size() >= 1);

        // Get explicit precondition
        const std::vector<int> pre =
            pasmt_to_vector(op.get_preconditions(), num_variables);

        for (const ProbabilisticOutcomeProxy outcome : outcomes) {
            const value_t probability = outcome.get_probability();

            for (const auto& effect : outcome.get_effects()) {
                const auto [var, val] = effect.get_fact();

                // Always produces / Sometimes produces
                ap_sp_probs.add_probability({var, val}, probability);

                if (const int pre_val = pre[var]; pre_val != -1) {
                    // Always consumes
                    ac_probs.add_probability({var, pre_val}, probability);
                }
            }
        }

        for (const auto [fact, prob] : ap_sp_probs) {
            auto var_constraints = constraints.begin() + ncc_offsets_[fact.var];
            var_constraints[fact.value].insert(op_id, prob);
        }

        for (const auto [fact, prob] : ac_probs) {
            auto var_constraints = constraints.begin() + ncc_offsets_[fact.var];
            var_constraints[fact.value].insert(op_id, -prob);
        }

        ap_sp_probs.clear();
        ac_probs.clear();
    }
}

void ROCConstraintGenerator::update_constraints(
    const State& state,
    lp::LPSolver& solver)
{
    // Set outflow of 1 for all state facts
    for (std::size_t var = 0; var < state.size(); ++var) {
        const std::size_t c_index = ncc_offsets_[var] + state[var];
        solver.set_constraint_lower_bound(c_index, -1.0);
    }
}

void ROCConstraintGenerator::reset_constraints(
    const State& state,
    lp::LPSolver& solver)
{
    // Reset the coefficients to zero
    for (std::size_t var = 0; var < state.size(); ++var) {
        const std::size_t c_index = ncc_offsets_[var] + state[var];
        solver.set_constraint_lower_bound(c_index, 0.0);
    }
}

std::unique_ptr<ConstraintGenerator>
ROCConstraintGeneratorFactory::construct_constraint_generator(
    const SharedProbabilisticTask&)
{
    return std::make_unique<ROCConstraintGenerator>();
}

} // namespace probfd::occupation_measures
