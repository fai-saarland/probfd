#include "downward/planning_task.h"

#include "downward/axiom_space.h"
#include "downward/goal_fact_list.h"
#include "downward/initial_state_values.h"
#include "downward/operator_space.h"
#include "downward/variable_space.h"

namespace downward {

const VariableSpace& get_variables(const PlanningTaskTuple& task)
{
    return get<VariableSpace&>(task);
}

VariableSpace& get_variables(PlanningTaskTuple& task)
{
    return get<VariableSpace&>(task);
}

const VariableSpace& get_variables(const UniquePlanningTask& task)
{
    return *get_unique<VariableSpace>(task);
}

const VariableSpace& get_variables(const SharedPlanningTask& task)
{
    return *get_shared<VariableSpace>(task);
}

const std::shared_ptr<VariableSpace>&
get_shared_variables(const SharedPlanningTask& task)
{
    return get_shared<VariableSpace>(task);
}

const AxiomSpace& get_axioms(const PlanningTaskTuple& task)
{
    return get<AxiomSpace&>(task);
}

AxiomSpace& get_axioms(PlanningTaskTuple& task)
{
    return get<AxiomSpace&>(task);
}

const AxiomSpace& get_axioms(const UniquePlanningTask& task)
{
    return *get_unique<AxiomSpace>(task);
}

const AxiomSpace& get_axioms(const SharedPlanningTask& task)
{
    return *get_shared<AxiomSpace>(task);
}

const std::shared_ptr<AxiomSpace>&
get_shared_axioms(const SharedPlanningTask& task)
{
    return get_shared<AxiomSpace>(task);
}

const OperatorSpace& get_operators(const PlanningTaskTuple& task)
{
    return get<OperatorSpace&>(task);
}

OperatorSpace& get_operators(PlanningTaskTuple& task)
{
    return get<OperatorSpace&>(task);
}

const OperatorSpace& get_operators(const UniquePlanningTask& task)
{
    return *get_unique<OperatorSpace>(task);
}

const OperatorSpace& get_operators(const SharedPlanningTask& task)
{
    return *get_shared<OperatorSpace>(task);
}

const std::shared_ptr<OperatorSpace>&
get_shared_operators(const SharedPlanningTask& task)
{
    return get_shared<OperatorSpace>(task);
}

const InitialStateValues& get_init(const PlanningTaskTuple& task)
{
    return get<InitialStateValues&>(task);
}

InitialStateValues& get_init(PlanningTaskTuple& task)
{
    return get<InitialStateValues&>(task);
}

const InitialStateValues& get_init(const UniquePlanningTask& task)
{
    return *get_unique<InitialStateValues>(task);
}

const InitialStateValues& get_init(const SharedPlanningTask& task)
{
    return *get_shared<InitialStateValues>(task);
}

const std::shared_ptr<InitialStateValues>&
get_shared_init(const SharedPlanningTask& task)
{
    return get_shared<InitialStateValues>(task);
}

const GoalFactList& get_goal(const PlanningTaskTuple& task)
{
    return get<GoalFactList&>(task);
}

GoalFactList& get_goal(PlanningTaskTuple& task)
{
    return get<GoalFactList&>(task);
}

const GoalFactList& get_goal(const UniquePlanningTask& task)
{
    return *get_unique<GoalFactList>(task);
}

const GoalFactList& get_goal(const SharedPlanningTask& task)
{
    return *get_shared<GoalFactList>(task);
}

const std::shared_ptr<GoalFactList>&
get_shared_goal(const SharedPlanningTask& task)
{
    return get_shared<GoalFactList>(task);
}

} // namespace downward
