#ifndef PROBFD_HEURISTICS_LP_HEURISTIC_H
#define PROBFD_HEURISTICS_LP_HEURISTIC_H

#include "probfd/fdr_types.h"
#include "probfd/heuristic.h"
#include "probfd/probabilistic_task.h"

#include "downward/task_utils/task_properties.h"

#include "downward/lp/lp_solver.h"

#include <memory>
#include <optional>
#include <vector>

namespace probfd::heuristics {

namespace detail {
/// The termination costs of goal and non-goal states, if terminating is
/// trivially the cost-optimal choice in such states.
struct TrivialTerminationCosts {
    std::optional<value_t> goal;
    std::optional<value_t> non_goal;
};

/**
 * @brief Determines for goal and non-goal states whether terminating is
 * trivially the cost-optimal choice.
 *
 * If all operator costs are non-negative, the expected cost of every policy
 * is at least the smallest termination cost. Terminating is then cost-optimal
 * in all states whose termination cost is the smallest termination cost.
 */
TrivialTerminationCosts
get_trivial_termination_costs(const SharedProbabilisticTask& task);
} // namespace detail

/**
 * @brief Base class for heuristics based on linear programming.
 *
 * This class uses CRTP and requires the methods:
 *
 * ```
 * void update_constraints(const State& state) const;
 * void reset_constraints(const State& state) const;
 * ```
 *
 * If terminating is trivially the cost-optimal choice in a state (see
 * detail::get_trivial_termination_costs), the state is evaluated to its
 * termination cost without solving the linear program.
 */
template <typename Derived>
class LPHeuristic : public FDRHeuristic {
protected:
    mutable downward::lp::LPSolver lp_solver_;

private:
    std::shared_ptr<downward::GoalFactList> goals_;
    detail::TrivialTerminationCosts trivial_termination_costs_;

public:
    LPHeuristic(
        downward::lp::LPSolverType solver_type,
        const SharedProbabilisticTask& task)
        : lp_solver_(solver_type)
        , goals_(get_shared_goal(task))
        , trivial_termination_costs_(
              detail::get_trivial_termination_costs(task))
    {
    }

    value_t evaluate(const downward::State& state) const final
    {
        assert(!lp_solver_.has_temporary_constraints());

        if (trivial_termination_costs_.goal ||
            trivial_termination_costs_.non_goal) {
            const std::optional<value_t>& termination_cost =
                downward::task_properties::is_goal_state(*goals_, state)
                    ? trivial_termination_costs_.goal
                    : trivial_termination_costs_.non_goal;

            if (termination_cost) {
                return *termination_cost;
            }
        }

        static_cast<const Derived*>(this)->update_constraints(state);

        lp_solver_.solve();

        const value_t result = lp_solver_.has_optimal_solution()
                                   ? lp_solver_.get_objective_value()
                                   : INFINITE_VALUE;

        lp_solver_.clear_temporary_constraints();
        static_cast<const Derived*>(this)->reset_constraints(state);

        return result;
    }
};

} // namespace probfd::heuristics

#endif