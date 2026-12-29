#ifndef PROBFD_MERGE_AND_SHRINK_DISTANCES_H
#define PROBFD_MERGE_AND_SHRINK_DISTANCES_H

#include "probfd/merge_and_shrink/types.h"

#include "probfd/value_type.h"

#include <cassert>
#include <span>
#include <vector>

/*
  TODO: Possible interface improvements for this class:
  - Check TODOs in implementation file.

  (Many of these would need performance tests, as distance computation
  can be one of the bottlenecks in our code.)
*/

namespace downward::utils {
class LogProxy;
}

namespace probfd {
template <typename State>
class Heuristic;
}

namespace probfd::merge_and_shrink {
class Labels;
class TransitionSystem;
} // namespace probfd::merge_and_shrink

namespace probfd::merge_and_shrink {

static constexpr value_t DISTANCE_UNKNOWN =
    std::numeric_limits<value_t>::quiet_NaN();

class Distances {
    std::vector<bool> liveness;
    std::vector<value_t> goal_distances;

    bool liveness_computed = false;
    bool goal_distances_computed = false;

public:
    bool is_liveness_computed() const { return liveness_computed; }

    bool are_goal_distances_computed() const { return goal_distances_computed; }

    bool is_alive(int state) const
    {
        assert(is_liveness_computed());
        return liveness[state];
    }

    value_t get_goal_distance(int state) const
    {
        assert(are_goal_distances_computed());
        return goal_distances[state];
    }

    std::vector<value_t> extract_goal_distances()
    { return std::move(goal_distances); }

    /*
      Computes the goal distances with a constant lower bound as the initial
      estimate, see get_cost_lower_bound.
    */
    void compute_distances(
        const Labels& labels,
        const TerminationCostPair& termination_costs,
        const TransitionSystem& transition_system,
        bool compute_liveness,
        downward::utils::LogProxy& log);

    void compute_distances(
        const Labels& labels,
        const TerminationCostPair& termination_costs,
        const TransitionSystem& transition_system,
        bool compute_liveness,
        downward::utils::LogProxy& log,
        const Heuristic<int>& heuristic);

    /*
      Update distances according to the given abstraction. If the abstraction
      is not f-preserving, distances are directly recomputed.

      It is OK for the abstraction to drop states, but then all
      dropped states must be unreachable or irrelevant. (Otherwise,
      the method might fail to detect that the distance information is
      out of date.)
    */
    void apply_abstraction(
        const Labels& labels,
        const TerminationCostPair& termination_costs,
        const TransitionSystem& transition_system,
        const StateEquivalenceRelation& state_equivalence_relation,
        bool compute_liveness,
        downward::utils::LogProxy& log);

    void dump(downward::utils::LogProxy& log) const;

    void statistics(
        const TransitionSystem& transition_system,
        downward::utils::LogProxy& log) const;
};

/// Computes the forward-reachable states of a transition system for the given
/// initial state.
void compute_forward_reachability(
    const TransitionSystem& transition_system,
    std::predicate<int> auto is_state_pruned,
    std::vector<bool>& is_reachable,
    int init_state,
    std::vector<int>& queue);

/// Computes the forward-reachable states of a transition system for the given
/// initial state.
void compute_forward_reachability(
    const TransitionSystem& transition_system,
    std::invocable<int> auto is_pruned,
    std::vector<bool>& reachability);

/*
  Returns a lower bound on the goal distances of all abstract states: the
  minimum of both termination costs if all label costs are non-negative,
  negative infinity otherwise.
*/
value_t get_cost_lower_bound(
    const Labels& labels,
    const TerminationCostPair& termination_costs);

/*
  Computes the goal distances of the abstract states. The termination cost of
  an abstract non-goal state is the non-goal termination cost. An abstract goal
  state may also represent non-goal states, so its termination cost is the
  minimum of both termination costs.
*/
void compute_goal_distances(
    const Labels& labels,
    const TerminationCostPair& termination_costs,
    const TransitionSystem& transition_system,
    std::span<value_t> distances);

void compute_goal_distances(
    const Labels& labels,
    const TerminationCostPair& termination_costs,
    const TransitionSystem& transition_system,
    std::span<value_t> distances,
    const Heuristic<int>& heuristic);

} // namespace probfd::merge_and_shrink

#include "probfd/merge_and_shrink/transition_system.h"

#include <algorithm>
#include <ranges>

namespace probfd::merge_and_shrink {

void compute_forward_reachability(
    const TransitionSystem& transition_system,
    std::predicate<int> auto is_state_pruned,
    std::vector<bool>& is_reachable,
    int init_state,
    std::vector<int>& queue)
{
    if (is_state_pruned(init_state)) return;

    std::vector<std::vector<int>> forward_graph(transition_system.get_size());
    for (const auto& local_label_info : transition_system.label_infos()) {
        for (const auto& [src, targets] : local_label_info.get_transitions()) {
            // Skip pruned transitions
            if (std::ranges::any_of(targets, is_state_pruned)) continue;

            for (auto& edges = forward_graph[src]; int target : targets) {
                edges.emplace_back(target);
            }
        }
    }

    is_reachable[init_state] = true;
    queue.push_back(init_state);

    do {
        const int state = queue.back();
        queue.pop_back();

        for (int successor : forward_graph[state]) {
            if (is_reachable[successor]) continue;
            is_reachable[successor] = true;
            queue.push_back(successor);
        }
    } while (!queue.empty());
}

void compute_forward_reachability(
    const TransitionSystem& transition_system,
    std::invocable<int> auto is_pruned,
    std::vector<bool>& reachability)
{
    const int init_state = transition_system.get_init_state();

    std::vector<int> queue;
    queue.reserve(transition_system.get_size());

    compute_forward_reachability(
        transition_system,
        is_pruned,
        reachability,
        init_state,
        queue);
}

} // namespace probfd::merge_and_shrink

#endif
