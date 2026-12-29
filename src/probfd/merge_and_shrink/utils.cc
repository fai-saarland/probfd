#include "probfd/merge_and_shrink/utils.h"

#include "probfd/merge_and_shrink/distances.h"
#include "probfd/merge_and_shrink/transition_system.h"

#include "probfd/merge_and_shrink/factored_transition_system.h"
#include "probfd/merge_and_shrink/shrink_strategies/shrink_strategy.h"

#include "downward/utils/log_proxy.h"
#include "downward/utils/math.h"

#include <cassert>
#include <cmath>
#include <limits>
#include <stdexcept>

using namespace std;
using namespace downward;

namespace probfd::merge_and_shrink {

pair<std::size_t, std::size_t> compute_shrink_sizes(
    std::size_t size1,
    std::size_t size2,
    std::size_t max_states_before_merge,
    std::size_t max_states_after_merge)
{
    // Bound both sizes by max allowed size before merge.
    std::size_t new_size1 = min(size1, max_states_before_merge);
    std::size_t new_size2 = min(size2, max_states_before_merge);

    if (!utils::is_product_within_limit(
            new_size1,
            new_size2,
            max_states_after_merge)) {
        if (const auto balanced_size =
                static_cast<std::size_t>(sqrt(max_states_after_merge));
            new_size1 <= balanced_size) {
            // Size of the first transition system is small enough. Use whatever
            // is left for the second transition system.
            new_size2 = max_states_after_merge / new_size1;
        } else if (new_size2 <= balanced_size) {
            // Inverted case as before.
            new_size1 = max_states_after_merge / new_size2;
        } else {
            // Both transition systems are too big. We set both target sizes
            // to balanced_size. An alternative would be to set one to
            // N1 = balanced_size and the other to N2 = max_states_after_merge /
            // balanced_size, to get closer to the allowed maximum.
            // However, this would make little difference (N2 would
            // always be N1, N1 + 1 or N1 + 2), and our solution has the
            // advantage of treating the transition systems symmetrically.
            new_size1 = balanced_size;
            new_size2 = balanced_size;
        }
    }

    assert(new_size1 <= size1 && new_size2 <= size2);
    assert(new_size1 <= max_states_before_merge);
    assert(new_size2 <= max_states_before_merge);
    assert(new_size1 * new_size2 <= max_states_after_merge);

    return make_pair(new_size1, new_size2);
}

/*
  This method checks if the transition system of the factor at index violates
  the size limit given via new_size (e.g. as computed by compute_shrink_sizes)
  or the threshold shrink_threshold_before_merge that triggers shrinking even
  if the size limit is not violated. If so, trigger the shrinking process.
  Return true iff the factor was actually shrunk.
*/
static bool shrink_factor(
    FactoredTransitionSystem& fts,
    int index,
    std::size_t new_size,
    std::size_t shrink_threshold_before_merge,
    const shrink_strategies::ShrinkStrategy& shrink_strategy,
    bool compute_goal_distances,
    bool compute_liveness,
    utils::LogProxy& log)
{
    /*
      TODO: think about factoring out common logic of this function and the
      function copy_and_shrink_ts in merge_scoring_function_miasm_utils.cc.
    */
    const TransitionSystem& ts = fts.get_transition_system(index);
    if (const std::size_t num_states = ts.get_size();
        num_states > min(new_size, shrink_threshold_before_merge)) {
        if (log.is_at_least_verbose()) {
            log.print("{} current size: {}", ts.tag(), num_states);
            if (new_size < num_states)
                log.println(" (new size limit: {})", new_size);
            else
                log.println(
                    " (shrink threshold: {})",
                    shrink_threshold_before_merge);
        }

        const Distances& distances = fts.get_distances(index);
        const StateEquivalenceRelation equivalence_relation =
            shrink_strategy.compute_equivalence_relation(
                fts.get_labels(),
                ts,
                distances,
                new_size,
                log);

        // TODO: We currently violate this; see issue250
        // assert(equivalence_relation.size() <= target_size);

        return fts.apply_abstraction(
            index,
            equivalence_relation,
            compute_goal_distances,
            compute_liveness,
            log);
    }
    return false;
}

bool shrink_before_merge_step(
    FactoredTransitionSystem& fts,
    int index1,
    int index2,
    size_t max_states,
    size_t max_states_before_merge,
    size_t shrink_threshold_before_merge,
    const shrink_strategies::ShrinkStrategy& shrink_strategy,
    bool compute_goal_distances,
    bool compute_liveness,
    utils::LogProxy& log)
{
    /*
      Compute the size limit for both transition systems as imposed by
      max_states and max_states_before_merge.
    */
    auto [left_size, right_size] = compute_shrink_sizes(
        fts.get_transition_system(index1).get_size(),
        fts.get_transition_system(index2).get_size(),
        max_states_before_merge,
        max_states);

    /*
      For both transition systems, possibly compute and apply an
      abstraction.
      TODO: we could better use the given limit by increasing the size limit
      for the second shrinking if the first shrinking was larger than
      required.
    */
    const bool shrunk1 = shrink_factor(
        fts,
        index1,
        left_size,
        shrink_threshold_before_merge,
        shrink_strategy,
        compute_goal_distances,
        compute_liveness,
        log);

    if (shrunk1) {
        fts.statistics(index1, log);
    }

    const bool shrunk2 = shrink_factor(
        fts,
        index2,
        right_size,
        shrink_threshold_before_merge,
        shrink_strategy,
        compute_goal_distances,
        compute_liveness,
        log);

    if (shrunk2) {
        fts.statistics(index2, log);
    }

    return shrunk1 || shrunk2;
}

vector<int> compute_abstraction_mapping(
    int num_states,
    const StateEquivalenceRelation& equivalence_relation)
{
    vector abstraction_mapping(num_states, PRUNED_STATE);
    for (size_t class_no = 0; class_no < equivalence_relation.size();
         ++class_no) {
        const StateEquivalenceClass& state_equivalence_class =
            equivalence_relation[class_no];

        for (const int state : state_equivalence_class) {
            assert(abstraction_mapping[state] == PRUNED_STATE);
            abstraction_mapping[state] = class_no;
        }
    }

    return abstraction_mapping;
}

bool is_goal_relevant(const TransitionSystem& ts)
{
    const int num_states = ts.get_size();

    return std::ranges::any_of(std::views::iota(0, num_states), [&](int state) {
        return !ts.is_goal_state(state);
    });
}

void handle_shrink_limit_options_defaults(
    int& max_states,
    int& max_states_before_merge,
    int& threshold_before_merge,
    utils::LogProxy& log)
{
    // If none of the two state limits has been set: set default limit.
    if (max_states == -1 && max_states_before_merge == -1) {
        max_states = 50000;
    }

    // If exactly one of the max_states options has been set, set the other
    // so that it imposes no further limits.
    if (max_states_before_merge == -1) {
        max_states_before_merge = max_states;
    } else if (max_states == -1) {
        int n = max_states_before_merge;
        if (utils::is_product_within_limit(
                n,
                n,
                std::numeric_limits<int>::max())) {
            max_states = n * n;
        } else {
            max_states = std::numeric_limits<int>::max();
        }
    }

    if (max_states_before_merge > max_states) {
        if (log.is_warning()) {
            log.println(
                "warning: max_states_before_merge exceeds max_states, "
                "correcting.");
        }
        max_states_before_merge = max_states;
    }

    if (max_states < 1) {
        throw std::invalid_argument(
            "Transition system size must be at least 1");
    }

    if (max_states_before_merge < 1) {
        throw std::invalid_argument(
            "Transition system size before merge must be at least 1");
    }

    if (threshold_before_merge == -1) {
        threshold_before_merge = max_states_before_merge;
    }
    if (threshold_before_merge < 1) {
        throw std::invalid_argument("Threshold must be at least 1");
    }
    if (threshold_before_merge > max_states) {
        if (log.is_warning()) {
            log.println("warning: threshold exceeds max_states, correcting");
        }
        threshold_before_merge = max_states;
    }
}

} // namespace probfd::merge_and_shrink