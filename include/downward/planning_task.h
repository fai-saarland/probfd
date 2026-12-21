#ifndef PLANNING_TASK_H
#define PLANNING_TASK_H

#include "downward/tuple_utils.h"

#include <memory>
#include <tuple>

namespace downward {
class VariableSpace;
class AxiomSpace;
class OperatorSpace;
class GoalFactList;
class InitialStateValues;
} // namespace downward

namespace downward {

using PlanningTaskTuple = std::tuple<
    VariableSpace&,
    AxiomSpace&,
    OperatorSpace&,
    GoalFactList&,
    InitialStateValues&>;

using UniquePlanningTask = std::tuple<
    std::unique_ptr<VariableSpace>,
    std::unique_ptr<AxiomSpace>,
    std::unique_ptr<OperatorSpace>,
    std::unique_ptr<GoalFactList>,
    std::unique_ptr<InitialStateValues>>;

using SharedPlanningTask = std::tuple<
    std::shared_ptr<VariableSpace>,
    std::shared_ptr<AxiomSpace>,
    std::shared_ptr<OperatorSpace>,
    std::shared_ptr<GoalFactList>,
    std::shared_ptr<InitialStateValues>>;

const VariableSpace& get_variables(const PlanningTaskTuple& task);

VariableSpace& get_variables(PlanningTaskTuple& task);

const VariableSpace& get_variables(const UniquePlanningTask& task);

const VariableSpace& get_variables(const SharedPlanningTask& task);

const std::shared_ptr<VariableSpace>&
get_shared_variables(const SharedPlanningTask& task);

const AxiomSpace& get_axioms(const PlanningTaskTuple& task);

AxiomSpace& get_axioms(PlanningTaskTuple& task);

const AxiomSpace& get_axioms(const UniquePlanningTask& task);

const AxiomSpace& get_axioms(const SharedPlanningTask& task);

const std::shared_ptr<AxiomSpace>&
get_shared_axioms(const SharedPlanningTask& task);

const OperatorSpace& get_operators(const PlanningTaskTuple& task);

OperatorSpace& get_operators(PlanningTaskTuple& task);

const OperatorSpace& get_operators(const UniquePlanningTask& task);

const OperatorSpace& get_operators(const SharedPlanningTask& task);

const std::shared_ptr<OperatorSpace>&
get_shared_operators(const SharedPlanningTask& task);

const InitialStateValues& get_init(const PlanningTaskTuple& task);

InitialStateValues& get_init(PlanningTaskTuple& task);

const InitialStateValues& get_init(const UniquePlanningTask& task);

const InitialStateValues& get_init(const SharedPlanningTask& task);

const std::shared_ptr<InitialStateValues>&
get_shared_init(const SharedPlanningTask& task);

const GoalFactList& get_goal(const PlanningTaskTuple& task);

GoalFactList& get_goal(PlanningTaskTuple& task);

const GoalFactList& get_goal(const UniquePlanningTask& task);

const GoalFactList& get_goal(const SharedPlanningTask& task);

const std::shared_ptr<GoalFactList>&
get_shared_goal(const SharedPlanningTask& task);

} // namespace downward

#endif
