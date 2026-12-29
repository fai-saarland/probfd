#include "downward/landmarks/landmark_factory_rpg_exhaust.h"

#include "downward/landmarks/landmark.h"

#include "downward/abstract_task.h"
#include "downward/goal_fact_list.h"
#include "downward/initial_state_values.h"
#include "downward/state.h"

#include "downward/utils/verbosity.h"

#include <vector>

using namespace std;

namespace downward::landmarks {
/* Problem: We don't get any orders here. (All we have is the reasonable orders
   that are inferred later.) It's thus best to combine this landmark generation
   method with others, don't use it by itself. */

LandmarkFactoryRpgExhaust::LandmarkFactoryRpgExhaust(
    utils::Verbosity verbosity,
    bool use_unary_relaxation)
    : LandmarkFactoryRelaxation(verbosity)
    , use_unary_relaxation(use_unary_relaxation)
{
}

void LandmarkFactoryRpgExhaust::generate_relaxed_landmarks(
    const SharedAbstractTask& task,
    Exploration& exploration)
{
    const auto& [variables, goals, init_vals] = to_refs(
        slice_shared<VariableSpace, GoalFactList, InitialStateValues>(task));

    if (log.is_at_least_normal()) {
        log << "Generating landmarks by testing all facts with RPG method"
            << endl;
    }

    // insert goal landmarks and mark them as goals
    for (FactPair goal : goals) {
        Landmark landmark({goal}, false, false, true);
        lm_graph->add_landmark(std::move(landmark));
    }

    // test all other possible facts
    const State initial_state = init_vals.get_initial_state();

    for (VariableProxy var : variables) {
        for (int value = 0; value < var.get_domain_size(); ++value) {
            const FactPair lm(var.get_id(), value);
            if (!lm_graph->contains_simple_landmark(lm)) {
                Landmark landmark({lm}, false, false);
                if (!relaxed_task_solvable(
                        goals,
                        initial_state,
                        exploration,
                        landmark,
                        use_unary_relaxation)) {
                    lm_graph->add_landmark(std::move(landmark));
                }
            }
        }
    }
}

bool LandmarkFactoryRpgExhaust::supports_conditional_effects() const
{
    return false;
}

} // namespace downward::landmarks
