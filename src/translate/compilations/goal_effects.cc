#include "translate/compilations/goal_effects.h"

#include "translate/sas_tasks.h"

#include <algorithm>
#include <format>
#include <string>
#include <utility>
#include <vector>

namespace translate::compilations {

namespace {

// The value of a binary variable that makes it true.
constexpr int TRUE_VALUE = 0;

// The value of a binary variable that makes it false.
constexpr int FALSE_VALUE = 1;

// Adds a binary variable that is false in the initial state.
int add_binary_variable(SASTask& sas_task, const std::string& name, int layer)
{
    SASVariables& variables = sas_task.variables;
    const int var = static_cast<int>(variables.ranges.size());
    variables.ranges.push_back(2);
    variables.axiom_layers.push_back(layer);
    variables.value_names.push_back(
        {std::format("Atom {}()", name),
         std::format("NegatedAtom {}()", name)});
    sas_task.init.values.push_back(FALSE_VALUE);
    return var;
}

} // namespace

std::vector<SASEffect> make_goal_effects(SASTask& sas_task)
{
    const std::vector<int>& layers = sas_task.variables.axiom_layers;
    const bool has_derived_goal =
        std::ranges::any_of(sas_task.goal.pairs | views::vars, [&](int var) {
            return layers[var] != -1;
        });

    if (!has_derived_goal) {
        std::vector<SASEffect> goal_effects;
        goal_effects.reserve(sas_task.goal.pairs.size());
        for (const FactPair& fact : sas_task.goal.pairs) {
            goal_effects.push_back({.fact = fact, .condition = {}});
        }
        return goal_effects;
    }

    // Above all layers, so that the goal variables are derived before.
    const int goal_layer = std::ranges::max(layers) + 1;
    const int given_up = add_binary_variable(sas_task, "given-up", -1);
    const int goal_reached =
        add_binary_variable(sas_task, "goal-reached", goal_layer);

    const FactPair given_up_fact{.var = given_up, .value = TRUE_VALUE};
    const FactPair goal_reached_fact{.var = goal_reached, .value = TRUE_VALUE};
    sas_task.axioms.emplace_back(sas_task.goal.pairs, goal_reached_fact);
    sas_task.axioms.emplace_back(
        std::vector<FactPair>{given_up_fact},
        goal_reached_fact);
    sas_task.goal = SASGoal({goal_reached_fact});

    return {{.fact = given_up_fact, .condition = {}}};
}

} // namespace translate::compilations
