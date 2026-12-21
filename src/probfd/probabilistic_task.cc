#include "probfd/probabilistic_task.h"

#include "probfd/probabilistic_operator_space.h"
#include "probfd/termination_costs.h"

#include "downward/axiom_space.h"
#include "downward/goal_fact_list.h"
#include "downward/initial_state_values.h"
#include "downward/operator_cost_function.h"
#include "downward/variable_space.h"

namespace probfd {

const downward::VariableSpace& get_variables(const ProbabilisticTaskTuple& task)
{
    return get<downward::VariableSpace&>(task);
}

downward::VariableSpace& get_variables(ProbabilisticTaskTuple& task)
{
    return get<downward::VariableSpace&>(task);
}

const downward::VariableSpace&
get_variables(const UniqueProbabilisticTask& task)
{
    return *get_unique<downward::VariableSpace>(task);
}

const downward::VariableSpace&
get_variables(const SharedProbabilisticTask& task)
{
    return *get_shared<downward::VariableSpace>(task);
}

const std::shared_ptr<downward::VariableSpace>&
get_shared_variables(const SharedProbabilisticTask& task)
{
    return get_shared<downward::VariableSpace>(task);
}

const downward::AxiomSpace& get_axioms(const ProbabilisticTaskTuple& task)
{
    return get<downward::AxiomSpace&>(task);
}

downward::AxiomSpace& get_axioms(ProbabilisticTaskTuple& task)
{
    return get<downward::AxiomSpace&>(task);
}

const downward::AxiomSpace& get_axioms(const UniqueProbabilisticTask& task)
{
    return *get_unique<downward::AxiomSpace>(task);
}

const downward::AxiomSpace& get_axioms(const SharedProbabilisticTask& task)
{
    return *get_shared<downward::AxiomSpace>(task);
}

const std::shared_ptr<downward::AxiomSpace>&
get_shared_axioms(const SharedProbabilisticTask& task)
{
    return get_shared<downward::AxiomSpace>(task);
}

const ProbabilisticOperatorSpace&
get_operators(const ProbabilisticTaskTuple& task)
{
    return get<ProbabilisticOperatorSpace&>(task);
}

ProbabilisticOperatorSpace& get_operators(ProbabilisticTaskTuple& task)
{
    return get<ProbabilisticOperatorSpace&>(task);
}

const ProbabilisticOperatorSpace&
get_operators(const UniqueProbabilisticTask& task)
{
    return *get_unique<ProbabilisticOperatorSpace>(task);
}

const ProbabilisticOperatorSpace&
get_operators(const SharedProbabilisticTask& task)
{
    return *get_shared<ProbabilisticOperatorSpace>(task);
}

const std::shared_ptr<ProbabilisticOperatorSpace>&
get_shared_operators(const SharedProbabilisticTask& task)
{
    return get_shared<ProbabilisticOperatorSpace>(task);
}

const downward::InitialStateValues& get_init(const ProbabilisticTaskTuple& task)
{
    return get<downward::InitialStateValues&>(task);
}

downward::InitialStateValues& get_init(ProbabilisticTaskTuple& task)
{
    return get<downward::InitialStateValues&>(task);
}

const downward::InitialStateValues&
get_init(const UniqueProbabilisticTask& task)
{
    return *get_unique<downward::InitialStateValues>(task);
}

const downward::InitialStateValues&
get_init(const SharedProbabilisticTask& task)
{
    return *get_shared<downward::InitialStateValues>(task);
}

const std::shared_ptr<downward::InitialStateValues>&
get_shared_init(const SharedProbabilisticTask& task)
{
    return get_shared<downward::InitialStateValues>(task);
}

const downward::GoalFactList& get_goal(const ProbabilisticTaskTuple& task)
{
    return get<downward::GoalFactList&>(task);
}

downward::GoalFactList& get_goal(ProbabilisticTaskTuple& task)
{
    return get<downward::GoalFactList&>(task);
}

const downward::GoalFactList& get_goal(const UniqueProbabilisticTask& task)
{
    return *get_unique<downward::GoalFactList>(task);
}

const downward::GoalFactList& get_goal(const SharedProbabilisticTask& task)
{
    return *get_shared<downward::GoalFactList>(task);
}

const std::shared_ptr<downward::GoalFactList>&
get_shared_goal(const SharedProbabilisticTask& task)
{
    return get_shared<downward::GoalFactList>(task);
}

const ProbabilisticOperatorCostFunction&
get_cost_function(const ProbabilisticTaskTuple& task)
{
    return get<ProbabilisticOperatorCostFunction&>(task);
}

ProbabilisticOperatorCostFunction&
get_cost_function(ProbabilisticTaskTuple& task)
{
    return get<ProbabilisticOperatorCostFunction&>(task);
}

const ProbabilisticOperatorCostFunction&
get_cost_function(const UniqueProbabilisticTask& task)
{
    return *get_unique<ProbabilisticOperatorCostFunction>(task);
}

const ProbabilisticOperatorCostFunction&
get_cost_function(const SharedProbabilisticTask& task)
{
    return *get_shared<ProbabilisticOperatorCostFunction>(task);
}

const std::shared_ptr<ProbabilisticOperatorCostFunction>&
get_shared_cost_function(const SharedProbabilisticTask& task)
{
    return get_shared<ProbabilisticOperatorCostFunction>(task);
}

const TerminationCosts&
get_termination_costs(const ProbabilisticTaskTuple& task)
{
    return get<TerminationCosts&>(task);
}

TerminationCosts& get_termination_costs(ProbabilisticTaskTuple& task)
{
    return get<TerminationCosts&>(task);
}

const TerminationCosts&
get_termination_costs(const UniqueProbabilisticTask& task)
{
    return *get_unique<TerminationCosts>(task);
}

const TerminationCosts&
get_termination_costs(const SharedProbabilisticTask& task)
{
    return *get_shared<TerminationCosts>(task);
}

const std::shared_ptr<TerminationCosts>&
get_shared_termination_costs(const SharedProbabilisticTask& task)
{
    return get_shared<TerminationCosts>(task);
}

} // namespace probfd
