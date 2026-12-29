#include <gtest/gtest.h>

#include "probfd/algorithms/ta_topological_value_iteration.h"

#include "probfd/heuristics/constant_heuristic.h"

#include "probfd/labelled_successor_pmf.h"
#include "probfd/mdp.h"
#include "probfd/value_type.h"

#include <chrono>
#include <vector>

using namespace probfd;

namespace {

struct Outcome {
    int successor;
    value_t probability;
};

struct ExplicitTransition {
    value_t cost;
    std::vector<Outcome> outcomes;
};

struct ExplicitState {
    bool is_goal;
    std::vector<ExplicitTransition> transitions;
};

// An MDP given by the list of its states and their transitions.
class ExplicitMDP : public MDP<int, const ExplicitTransition*> {
    std::vector<ExplicitState> states_;

public:
    explicit ExplicitMDP(std::vector<ExplicitState> states)
        : states_(std::move(states))
    {
    }

    StateID get_state_id(int state) override
    {
        return StateID(state);
    }

    int get_state(StateID state_id) override
    {
        return static_cast<int>(state_id.id);
    }

    void generate_applicable_actions(
        int state,
        std::vector<const ExplicitTransition*>& result) override
    {
        for (const ExplicitTransition& t : states_[state].transitions) {
            result.push_back(&t);
        }
    }

    void generate_action_transitions(
        int state,
        const ExplicitTransition* action,
        SuccessorPMF& result) override
    {
        for (const auto& [successor, probability] : action->outcomes) {
            if (successor == state) continue;
            result.add_non_source_probability(StateID(successor), probability);
        }
    }

    void generate_all_transitions(
        int state,
        std::vector<const ExplicitTransition*>& aops,
        std::vector<SuccessorPMF>& successors) override
    {
        for (const ExplicitTransition& t : states_[state].transitions) {
            aops.push_back(&t);
            generate_action_transitions(state, &t, successors.emplace_back());
        }
    }

    void generate_all_transitions(int state, std::vector<LPMFType>& transitions)
        override
    {
        for (const ExplicitTransition& t : states_[state].transitions) {
            auto& [action, successor_pmf] = transitions.emplace_back(&t);
            generate_action_transitions(state, &t, successor_pmf);
        }
    }

    value_t get_termination_cost(int state) override
    {
        return states_[state].is_goal ? 0_vt : INFINITE_VALUE;
    }

    value_t get_action_cost(const ExplicitTransition* action) override
    {
        return action->cost;
    }
};

std::vector<value_t> solve(ExplicitMDP& mdp, int num_states)
{
    using namespace algorithms::ta_topological_vi;

    TATopologicalValueIteration<int, const ExplicitTransition*> tatvi(
        0.0001,
        num_states);

    const heuristics::ConstantHeuristic<int> heuristic(0_vt);
    std::vector<value_t> values(num_states, 0_vt);

    // The value iteration does not terminate if the solvability of a state is
    // misjudged, so the time limit turns this into a test failure.
    tatvi.solve(mdp, heuristic, StateID(0), values, std::chrono::seconds(10));

    return values;
}

} // namespace

/*
  The states a, b and c form an SCC. The only transition of b leads to the dead
  end d with probability 0.5, so b is unsolvable from the start. The transition
  of a to b and the goal g must then be deactivated as well, otherwise a
  remains solvable via this transition and the value iteration does not
  terminate on the cycle between a and c.
*/
TEST(TopologicalValueIterationTests, test_transition_to_unsolvable_state)
{
    enum { A, B, C, D, G, NUM_STATES };

    ExplicitMDP mdp(
        {
            {.is_goal = false,
             .transitions =
                 {{.cost = 1_vt,
                   .outcomes = {{.successor = B, .probability = 0.5_vt},
                                {.successor = G, .probability = 0.5_vt}}},
                  {.cost = 1_vt,
                   .outcomes = {{.successor = C, .probability = 1_vt}}}}},
            {.is_goal = false,
             .transitions =
                 {{.cost = 1_vt,
                   .outcomes = {{.successor = A, .probability = 0.5_vt},
                                {.successor = D, .probability = 0.5_vt}}}}},
            {.is_goal = false,
             .transitions = {{.cost = 1_vt,
                              .outcomes = {{.successor = A,
                                            .probability = 1_vt}}}}},
            {.is_goal = false, .transitions = {}},
            {.is_goal = true, .transitions = {}},
        });

    const std::vector<value_t> values = solve(mdp, NUM_STATES);

    ASSERT_EQ(values[A], INFINITE_VALUE);
    ASSERT_EQ(values[B], INFINITE_VALUE);
    ASSERT_EQ(values[C], INFINITE_VALUE);
    ASSERT_EQ(values[D], INFINITE_VALUE);
    ASSERT_EQ(values[G], 0_vt);
}
