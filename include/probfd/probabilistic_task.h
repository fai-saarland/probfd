#ifndef PROBFD_PROBABILISTIC_TASK_H
#define PROBFD_PROBABILISTIC_TASK_H

#include "probfd/probabilistic_operator_cost_function_fwd.h"

#include "downward/abstract_task.h"

namespace probfd {
class ProbabilisticOperatorSpace;
class TerminationCosts;
} // namespace probfd

namespace probfd {

using ProbabilisticTaskTuple = std::tuple<
    downward::VariableSpace&,
    downward::AxiomSpace&,
    ProbabilisticOperatorSpace&,
    downward::GoalFactList&,
    downward::InitialStateValues&,
    ProbabilisticOperatorCostFunction&,
    TerminationCosts&>;

using UniqueProbabilisticTask = std::tuple<
    std::unique_ptr<downward::VariableSpace>,
    std::unique_ptr<downward::AxiomSpace>,
    std::unique_ptr<ProbabilisticOperatorSpace>,
    std::unique_ptr<downward::GoalFactList>,
    std::unique_ptr<downward::InitialStateValues>,
    std::unique_ptr<ProbabilisticOperatorCostFunction>,
    std::unique_ptr<TerminationCosts>>;

using SharedProbabilisticTask = std::tuple<
    std::shared_ptr<downward::VariableSpace>,
    std::shared_ptr<downward::AxiomSpace>,
    std::shared_ptr<ProbabilisticOperatorSpace>,
    std::shared_ptr<downward::GoalFactList>,
    std::shared_ptr<downward::InitialStateValues>,
    std::shared_ptr<ProbabilisticOperatorCostFunction>,
    std::shared_ptr<TerminationCosts>>;

const downward::VariableSpace&
get_variables(const ProbabilisticTaskTuple& task);

downward::VariableSpace& get_variables(ProbabilisticTaskTuple& task);

const downward::VariableSpace&
get_variables(const UniqueProbabilisticTask& task);

const downward::VariableSpace&
get_variables(const SharedProbabilisticTask& task);

const std::shared_ptr<downward::VariableSpace>&
get_shared_variables(const SharedProbabilisticTask& task);

const downward::AxiomSpace& get_axioms(const ProbabilisticTaskTuple& task);

downward::AxiomSpace& get_axioms(ProbabilisticTaskTuple& task);

const downward::AxiomSpace& get_axioms(const UniqueProbabilisticTask& task);

const downward::AxiomSpace& get_axioms(const SharedProbabilisticTask& task);

const std::shared_ptr<downward::AxiomSpace>&
get_shared_axioms(const SharedProbabilisticTask& task);

const ProbabilisticOperatorSpace&
get_operators(const ProbabilisticTaskTuple& task);

ProbabilisticOperatorSpace& get_operators(ProbabilisticTaskTuple& task);

const ProbabilisticOperatorSpace&
get_operators(const UniqueProbabilisticTask& task);

const ProbabilisticOperatorSpace&
get_operators(const SharedProbabilisticTask& task);

const std::shared_ptr<ProbabilisticOperatorSpace>&
get_shared_operators(const SharedProbabilisticTask& task);

const downward::InitialStateValues&
get_init(const ProbabilisticTaskTuple& task);

downward::InitialStateValues& get_init(ProbabilisticTaskTuple& task);

const downward::InitialStateValues&
get_init(const UniqueProbabilisticTask& task);

const downward::InitialStateValues&
get_init(const SharedProbabilisticTask& task);

const std::shared_ptr<downward::InitialStateValues>&
get_shared_init(const SharedProbabilisticTask& task);

const downward::GoalFactList& get_goal(const ProbabilisticTaskTuple& task);

downward::GoalFactList& get_goal(ProbabilisticTaskTuple& task);

const downward::GoalFactList& get_goal(const UniqueProbabilisticTask& task);

const downward::GoalFactList& get_goal(const SharedProbabilisticTask& task);

const std::shared_ptr<downward::GoalFactList>&
get_shared_goal(const SharedProbabilisticTask& task);

const ProbabilisticOperatorCostFunction&
get_cost_function(const ProbabilisticTaskTuple& task);

ProbabilisticOperatorCostFunction&
get_cost_function(ProbabilisticTaskTuple& task);

const ProbabilisticOperatorCostFunction&
get_cost_function(const UniqueProbabilisticTask& task);

const ProbabilisticOperatorCostFunction&
get_cost_function(const SharedProbabilisticTask& task);

const std::shared_ptr<ProbabilisticOperatorCostFunction>&
get_shared_cost_function(const SharedProbabilisticTask& task);

const TerminationCosts&
get_termination_costs(const ProbabilisticTaskTuple& task);

TerminationCosts& get_termination_costs(ProbabilisticTaskTuple& task);

const TerminationCosts&
get_termination_costs(const UniqueProbabilisticTask& task);

const TerminationCosts&
get_termination_costs(const SharedProbabilisticTask& task);

const std::shared_ptr<TerminationCosts>&
get_shared_termination_costs(const SharedProbabilisticTask& task);

} // namespace probfd

#endif
