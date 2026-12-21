#ifndef ABSTRACT_TASK_H
#define ABSTRACT_TASK_H

#include "downward/operator_cost_function_fwd.h"
#include "downward/planning_task.h"
#include "downward/tuple_utils.h"

#include <memory>
#include <tuple>

namespace downward {
class VariableSpace;
class AxiomSpace;
class OperatorSpace;
class ClassicalOperatorSpace;
class GoalFactList;
class InitialStateValues;
} // namespace downward

namespace downward {

using AbstractTaskTuple = std::tuple<
    VariableSpace&,
    AxiomSpace&,
    ClassicalOperatorSpace&,
    GoalFactList&,
    InitialStateValues&,
    OperatorIntCostFunction&>;

using AbstractTaskPtrTuple = std::tuple<
    VariableSpace*,
    AxiomSpace*,
    ClassicalOperatorSpace*,
    GoalFactList*,
    InitialStateValues*,
    OperatorIntCostFunction*>;

using UniqueAbstractTask = std::tuple<
    std::unique_ptr<VariableSpace>,
    std::unique_ptr<AxiomSpace>,
    std::unique_ptr<ClassicalOperatorSpace>,
    std::unique_ptr<GoalFactList>,
    std::unique_ptr<InitialStateValues>,
    std::unique_ptr<OperatorIntCostFunction>>;

using SharedAbstractTask = std::tuple<
    std::shared_ptr<VariableSpace>,
    std::shared_ptr<AxiomSpace>,
    std::shared_ptr<ClassicalOperatorSpace>,
    std::shared_ptr<GoalFactList>,
    std::shared_ptr<InitialStateValues>,
    std::shared_ptr<OperatorIntCostFunction>>;

const VariableSpace& get_variables(const AbstractTaskTuple& task);

VariableSpace& get_variables(AbstractTaskTuple& task);

const VariableSpace& get_variables(const UniqueAbstractTask& task);

const VariableSpace& get_variables(const SharedAbstractTask& task);

const std::shared_ptr<VariableSpace>&
get_shared_variables(const SharedAbstractTask& task);

const AxiomSpace& get_axioms(const AbstractTaskTuple& task);

AxiomSpace& get_axioms(AbstractTaskTuple& task);

const AxiomSpace& get_axioms(const UniqueAbstractTask& task);

const AxiomSpace& get_axioms(const SharedAbstractTask& task);

const std::shared_ptr<AxiomSpace>&
get_shared_axioms(const SharedAbstractTask& task);

const ClassicalOperatorSpace& get_operators(const AbstractTaskTuple& task);

ClassicalOperatorSpace& get_operators(AbstractTaskTuple& task);

const ClassicalOperatorSpace& get_operators(const UniqueAbstractTask& task);

const ClassicalOperatorSpace& get_operators(const SharedAbstractTask& task);

const std::shared_ptr<ClassicalOperatorSpace>&
get_shared_operators(const SharedAbstractTask& task);

const InitialStateValues& get_init(const AbstractTaskTuple& task);

InitialStateValues& get_init(AbstractTaskTuple& task);

const InitialStateValues& get_init(const UniqueAbstractTask& task);

const InitialStateValues& get_init(const SharedAbstractTask& task);

const std::shared_ptr<InitialStateValues>&
get_shared_init(const SharedAbstractTask& task);

const GoalFactList& get_goal(const AbstractTaskTuple& task);

GoalFactList& get_goal(AbstractTaskTuple& task);

const GoalFactList& get_goal(const UniqueAbstractTask& task);

const GoalFactList& get_goal(const SharedAbstractTask& task);

const std::shared_ptr<GoalFactList>&
get_shared_goal(const SharedAbstractTask& task);

const OperatorIntCostFunction& get_cost_function(const AbstractTaskTuple& task);

OperatorIntCostFunction& get_cost_function(AbstractTaskTuple& task);

const OperatorIntCostFunction&
get_cost_function(const UniqueAbstractTask& task);

const OperatorIntCostFunction&
get_cost_function(const SharedAbstractTask& task);

const std::shared_ptr<OperatorIntCostFunction>&
get_shared_cost_function(const SharedAbstractTask& task);

} // namespace downward

#endif
