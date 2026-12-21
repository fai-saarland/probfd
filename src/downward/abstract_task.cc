#include "downward/abstract_task.h"

#include "downward/axiom_space.h"
#include "downward/classical_operator_space.h"
#include "downward/goal_fact_list.h"
#include "downward/initial_state_values.h"
#include "downward/operator_cost_function.h"
#include "downward/variable_space.h"

namespace downward {

const VariableSpace& get_variables(const AbstractTaskTuple& task)
{
    return get<VariableSpace&>(task);
}

VariableSpace& get_variables(AbstractTaskTuple& task)
{
    return get<VariableSpace&>(task);
}

const VariableSpace& get_variables(const UniqueAbstractTask& task)
{
    return *get_unique<VariableSpace>(task);
}

const VariableSpace& get_variables(const SharedAbstractTask& task)
{
    return *get_shared<VariableSpace>(task);
}

const std::shared_ptr<VariableSpace>&
get_shared_variables(const SharedAbstractTask& task)
{
    return get_shared<VariableSpace>(task);
}

const AxiomSpace& get_axioms(const AbstractTaskTuple& task)
{
    return get<AxiomSpace&>(task);
}

AxiomSpace& get_axioms(AbstractTaskTuple& task)
{
    return get<AxiomSpace&>(task);
}

const AxiomSpace& get_axioms(const UniqueAbstractTask& task)
{
    return *get_unique<AxiomSpace>(task);
}

const AxiomSpace& get_axioms(const SharedAbstractTask& task)
{
    return *get_shared<AxiomSpace>(task);
}

const std::shared_ptr<AxiomSpace>&
get_shared_axioms(const SharedAbstractTask& task)
{
    return get_shared<AxiomSpace>(task);
}

const ClassicalOperatorSpace& get_operators(const AbstractTaskTuple& task)
{
    return get<ClassicalOperatorSpace&>(task);
}

ClassicalOperatorSpace& get_operators(AbstractTaskTuple& task)
{
    return get<ClassicalOperatorSpace&>(task);
}

const ClassicalOperatorSpace& get_operators(const UniqueAbstractTask& task)
{
    return *get_unique<ClassicalOperatorSpace>(task);
}

const ClassicalOperatorSpace& get_operators(const SharedAbstractTask& task)
{
    return *get_shared<ClassicalOperatorSpace>(task);
}

const std::shared_ptr<ClassicalOperatorSpace>&
get_shared_operators(const SharedAbstractTask& task)
{
    return get_shared<ClassicalOperatorSpace>(task);
}

const InitialStateValues& get_init(const AbstractTaskTuple& task)
{
    return get<InitialStateValues&>(task);
}

InitialStateValues& get_init(AbstractTaskTuple& task)
{
    return get<InitialStateValues&>(task);
}

const InitialStateValues& get_init(const UniqueAbstractTask& task)
{
    return *get_unique<InitialStateValues>(task);
}

const InitialStateValues& get_init(const SharedAbstractTask& task)
{
    return *get_shared<InitialStateValues>(task);
}

const std::shared_ptr<InitialStateValues>&
get_shared_init(const SharedAbstractTask& task)
{
    return get_shared<InitialStateValues>(task);
}

const GoalFactList& get_goal(const AbstractTaskTuple& task)
{
    return get<GoalFactList&>(task);
}

GoalFactList& get_goal(AbstractTaskTuple& task)
{
    return get<GoalFactList&>(task);
}

const GoalFactList& get_goal(const UniqueAbstractTask& task)
{
    return *get_unique<GoalFactList>(task);
}

const GoalFactList& get_goal(const SharedAbstractTask& task)
{
    return *get_shared<GoalFactList>(task);
}

const std::shared_ptr<GoalFactList>&
get_shared_goal(const SharedAbstractTask& task)
{
    return get_shared<GoalFactList>(task);
}

const OperatorIntCostFunction& get_cost_function(const AbstractTaskTuple& task)
{
    return get<OperatorIntCostFunction&>(task);
}

OperatorIntCostFunction& get_cost_function(AbstractTaskTuple& task)
{
    return get<OperatorIntCostFunction&>(task);
}

const OperatorIntCostFunction& get_cost_function(const UniqueAbstractTask& task)
{
    return *get_unique<OperatorIntCostFunction>(task);
}

const OperatorIntCostFunction& get_cost_function(const SharedAbstractTask& task)
{
    return *get_shared<OperatorIntCostFunction>(task);
}

const std::shared_ptr<OperatorIntCostFunction>&
get_shared_cost_function(const SharedAbstractTask& task)
{
    return get_shared<OperatorIntCostFunction>(task);
}

} // namespace downward
