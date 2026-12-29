#ifndef HEURISTICS_LM_CUT_LANDMARKS_H
#define HEURISTICS_LM_CUT_LANDMARKS_H

#include "downward/abstract_task.h"
#include "downward/state.h"

#include "downward/algorithms/priority_queues.h"

#include <cassert>
#include <downward/operator_cost_function.h>
#include <functional>
#include <memory>
#include <vector>

namespace downward {
class OperatorProxy;
}

namespace downward::lm_cut_heuristic {
// TODO: Fix duplication with the other relaxation heuristics.
struct RelaxedProposition;

enum PropositionStatus {
    UNREACHED = 0,
    REACHED = 1,
    GOAL_ZONE = 2,
    BEFORE_GOAL_ZONE = 3
};

struct RelaxedOperator {
    int original_op_id;
    std::vector<RelaxedProposition*> preconditions;
    std::vector<RelaxedProposition*> effects;
    int base_cost; // 0 for axioms, 1 for regular operators

    int cost;
    int unsatisfied_preconditions;
    int h_max_supporter_cost; // h_max_cost of h_max_supporter
    RelaxedProposition* h_max_supporter;
    RelaxedOperator(
        std::vector<RelaxedProposition*>&& pre,
        std::vector<RelaxedProposition*>&& eff,
        int op_id,
        int base)
        : original_op_id(op_id)
        , preconditions(pre)
        , effects(eff)
        , base_cost(base)
    {
    }

    inline void update_h_max_supporter();
};

struct RelaxedProposition {
    std::vector<RelaxedOperator*> precondition_of;
    std::vector<RelaxedOperator*> effect_of;

    PropositionStatus status;
    int h_max_cost;
};

class LandmarkCutLandmarks {
    std::shared_ptr<OperatorIntCostFunction> cost_function;
    std::vector<RelaxedOperator> relaxed_operators;
    std::vector<std::vector<RelaxedProposition>> propositions;
    RelaxedProposition artificial_precondition;
    RelaxedProposition artificial_goal;
    int num_propositions;
    priority_queues::AdaptiveQueue<RelaxedProposition*> priority_queue;

    void build_relaxed_operator(const OperatorProxy& op);
    void add_relaxed_operator(
        std::vector<RelaxedProposition*>&& precondition,
        std::vector<RelaxedProposition*>&& effects,
        int op_id,
        int base_cost);
    RelaxedProposition* get_proposition(const FactPair& fact);
    void setup_exploration_queue();
    void setup_exploration_queue_state(const State& state);
    void first_exploration(const State& state);
    void first_exploration_incremental(std::vector<RelaxedOperator*>& cut);
    void second_exploration(
        const State& state,
        std::vector<RelaxedProposition*>& second_exploration_queue,
        std::vector<RelaxedOperator*>& cut);

    void enqueue_if_necessary(RelaxedProposition* prop, int cost)
    {
        assert(cost >= 0);
        if (prop->status == UNREACHED || prop->h_max_cost > cost) {
            prop->status = REACHED;
            prop->h_max_cost = cost;
            priority_queue.push(cost, prop);
        }
    }

    void mark_goal_plateau(RelaxedProposition* subgoal);
    void validate_h_max() const;

public:
    using Landmark = std::vector<int>;
    using CostCallback = std::function<void(int)>;
    using LandmarkCallback = std::function<void(const Landmark&, int)>;

    explicit LandmarkCutLandmarks(const SharedAbstractTask& task);

    /*
      Compute LM-cut landmarks for the given state.

      If cost_callback is not nullptr, it is called once with the cost of each
      discovered landmark.

      If landmark_callback is not nullptr, it is called with each discovered
      landmark (as a vector of operator indices) and its cost. This requires
      making a copy of the landmark, so cost_callback should be used if only the
      cost of the landmark is needed.

      Returns true iff state is detected as a dead end.
    */
    bool compute_landmarks(
        const State& state,
        const CostCallback& cost_callback,
        const LandmarkCallback& landmark_callback);
};

inline void RelaxedOperator::update_h_max_supporter()
{
    assert(!unsatisfied_preconditions);
    for (size_t i = 0; i < preconditions.size(); ++i)
        if (preconditions[i]->h_max_cost > h_max_supporter->h_max_cost)
            h_max_supporter = preconditions[i];
    h_max_supporter_cost = h_max_supporter->h_max_cost;
}
} // namespace lm_cut_heuristic

#endif
