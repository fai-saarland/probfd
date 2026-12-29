#include "probfd/merge_and_shrink/shrink_strategies/shrink_strategy_probabilistic_bisimulation.h"

#include "probfd/merge_and_shrink/distances.h"
#include "probfd/merge_and_shrink/factored_transition_system.h"
#include "probfd/merge_and_shrink/transition_system.h"

#include "probfd/pmf.h"
#include "probfd/value_type.h"

#include "downward/utils/collections.h"
#include "downward/utils/exceptions.h"
#include "downward/utils/log_proxy.h"
#include "downward/utils/system.h"

#include <algorithm>
#include <cassert>
#include <compare>
#include <iostream>
#include <ranges>

using namespace std;
using namespace downward;

namespace probfd::merge_and_shrink::shrink_strategies {

namespace {

/* A successor signature characterizes the behaviour of an abstract
   state in so far as bisimulation cares about it. States with
   identical successor signature are not distinguished by
   bisimulation.

   Each entry in the vector is a pair of (label group ID, equivalence class of
   successor). The bisimulation algorithm requires that the vector is
   sorted and uniquified. */

using LabelTargetClassesPair = pair<int, PMF<int>>;
using SuccessorSignature = set<LabelTargetClassesPair>;

/*
  The following class encodes all we need to know about a state for
  bisimulation: its h value, which equivalence class ("group") it currently
  belongs to, its successor signature (see above), and what the original
  state is.
*/

struct Signature {
    int group;
    SuccessorSignature succ_signature;
    int state;

    Signature(int group_, int state_)
        : group(group_)
        , state(state_)
    {
    }
};

/*
  Two successor signatures are considered equal if they only differ in
  probabilities that are at most this far apart, since probabilities that are
  summed in a different order may differ slightly.
*/
constexpr value_t PROBABILITY_TOLERANCE = 10e-3;

/*
  Compares the label groups and the successor groups of two successor
  signatures, but not the probabilities.
*/
std::strong_ordering compare_successors(
    const SuccessorSignature& left,
    const SuccessorSignature& right)
{
    auto left_it = left.begin();
    auto right_it = right.begin();

    for (; left_it != left.end() && right_it != right.end();
         ++left_it, ++right_it) {
        const auto& [left_label_group, left_pmf] = *left_it;
        const auto& [right_label_group, right_pmf] = *right_it;

        if (const auto order = left_label_group <=> right_label_group;
            order != 0) {
            return order;
        }

        if (const auto order = std::lexicographical_compare_three_way(
                left_pmf.begin(),
                left_pmf.end(),
                right_pmf.begin(),
                right_pmf.end(),
                [](const auto& l, const auto& r) { return l.item <=> r.item; });
            order != 0) {
            return order;
        }
    }

    return (left_it != left.end()) <=> (right_it != right.end());
}

/*
  Compares the probabilities of two successor signatures with the same label
  groups and successor groups.
*/
std::strong_ordering compare_probabilities(
    const SuccessorSignature& left,
    const SuccessorSignature& right)
{
    for (const auto& [left_entry, right_entry] : std::views::zip(left, right)) {
        if (const auto order = std::lexicographical_compare_three_way(
                left_entry.second.begin(),
                left_entry.second.end(),
                right_entry.second.begin(),
                right_entry.second.end(),
                [](const auto& l, const auto& r) {
                    return std::strong_order(l.probability, r.probability);
                });
            order != 0) {
            return order;
        }
    }

    return std::strong_ordering::equal;
}

/*
  Orders the signatures by group, then by the label groups and the successor
  groups, then by the probabilities, and finally by the state. The states of a
  group thus form a contiguous subsequence, in which signatures that only differ
  in their probabilities are adjacent.
*/
bool signature_less(const Signature& left, const Signature& right)
{
    if (left.group != right.group) return left.group < right.group;

    const SuccessorSignature& left_succ = left.succ_signature;
    const SuccessorSignature& right_succ = right.succ_signature;

    if (const auto order = compare_successors(left_succ, right_succ);
        order != 0) {
        return order < 0;
    }

    if (const auto order = compare_probabilities(left_succ, right_succ);
        order != 0) {
        return order < 0;
    }

    return left.state < right.state;
}

/*
  Two states are bisimilar in the current iteration if their successor
  signatures have the same label groups and successor groups and their
  probabilities differ by at most PROBABILITY_TOLERANCE.
*/
bool are_successors_equivalent(
    const SuccessorSignature& left,
    const SuccessorSignature& right)
{
    if (compare_successors(left, right) != 0) return false;

    for (const auto& [left_entry, right_entry] : std::views::zip(left, right)) {
        for (const auto& [l, r] :
             std::views::zip(left_entry.second, right_entry.second)) {
            if (!is_approx_equal(
                    l.probability,
                    r.probability,
                    PROBABILITY_TOLERANCE)) {
                return false;
            }
        }
    }

    return true;
}

} // namespace

ShrinkStrategyProbabilisticBisimulation::
    ShrinkStrategyProbabilisticBisimulation(
        AtLimit at_limit,
        bool require_goal_distances)
    : at_limit(at_limit)
    , require_goal_distances(require_goal_distances)
{
}

static int initialize_groups(
    const TransitionSystem& ts,
    const Distances& distances,
    vector<int>& state_to_group)
{
    /* Group 0 holds all goal states.

       Each other group holds all states with one particular h value.

       Note that some goal state *must* exist because irrelevant and
       unreachable states are pruned before we shrink and we never
       perform the shrinking if that pruning shows that the problem is
       unsolvable.
    */

    std::map<value_t, int> h_to_group;
    int num_groups = 1; // Group 0 is for goal states.

    for (int state = 0; std::cmp_less(state, ts.get_size()); ++state) {
        if (ts.is_goal_state(state)) {
            assert(distances.get_goal_distance(state) == 0);
            state_to_group[state] = 0;
            continue;
        }

        value_t h = distances.get_goal_distance(state);

        auto [first, end] = std::make_pair(
            h_to_group.lower_bound(h - 1e-3),
            h_to_group.upper_bound(h + 1e-3));

        if (first == end) {
            auto [it, inserted] = h_to_group.emplace(h, num_groups);
            assert(inserted);
            state_to_group[state] = it->second;
            ++num_groups;
        } else {
            state_to_group[state] = first->second;
        }
    }

    return num_groups;
}

static void compute_signatures(
    const Labels& labels,
    const TransitionSystem& ts,
    vector<Signature>& signatures,
    const vector<int>& state_to_group)
{
    using namespace std::views;

    assert(signatures.empty());

    // Step 1: Compute bare state signatures (without transition information).
    for (int state = 0; std::cmp_less(state, ts.get_size()); ++state) {
        signatures.emplace_back(state_to_group[state], state);
    }

    // Step 2: Add transition information.
    // Note that the final result of the bisimulation may depend on the
    // order in which transitions are considered below.

    int label_group_counter = 0;

    for (const LocalLabelInfo& local_label_info : ts.label_infos()) {
        const auto& probabilities = local_label_info.get_probabilities(labels);
        for (const auto& [src, targets] : local_label_info.get_transitions()) {
            assert(signatures[src].state == src);

            PMF<int> successor_pmf;
            for (const auto& [target, probability] :
                 zip(targets, probabilities)) {
                successor_pmf.add_probability(
                    state_to_group[target],
                    probability);
            }
            signatures[src].succ_signature.emplace(
                label_group_counter,
                std::move(successor_pmf));
        }
        ++label_group_counter;
    }

    // Step 3: Canonicalize the representation. signature_less defines a
    // total order such that states that currently fall into the same group
    // form contiguous subsequences.

    ranges::sort(signatures, signature_less);
}

StateEquivalenceRelation
ShrinkStrategyProbabilisticBisimulation::compute_equivalence_relation(
    const Labels& labels,
    const TransitionSystem& ts,
    const Distances& distances,
    int target_size,
    utils::LogProxy&) const
{
    assert(distances.are_goal_distances_computed());
    const int num_states = ts.get_size();

    vector<int> state_to_group(num_states);

    int num_groups = initialize_groups(ts, distances, state_to_group);

    // TODO: We currently violate this; see issue250
    // assert(num_groups <= target_size);

    vector<Signature> signatures;
    signatures.reserve(num_states);

    for (bool stable = false; !stable && num_groups < target_size;
         signatures.clear()) {
        stable = true;

        compute_signatures(labels, ts, signatures, state_to_group);

        // Verify size of signatures.
        assert(std::cmp_equal(signatures.size(), num_states));

        int sig_end;

        for (int sig_start = 0; sig_start != num_states; sig_start = sig_end) {
            // Split the current group.
            int num_new_groups = 0;
            for (sig_end = sig_start + 1; sig_end < num_states; ++sig_end) {
                const Signature& prev_sig = signatures[sig_end - 1];
                const Signature& curr_sig = signatures[sig_end];

                if (prev_sig.group != curr_sig.group) break; // end of group

                // If successor sigs differ, split the group
                if (!are_successors_equivalent(
                        prev_sig.succ_signature,
                        curr_sig.succ_signature)) {
                    ++num_new_groups;
                }
            }

            if (num_new_groups == 0) {
                continue;
            }

            if (at_limit == AtLimit::RETURN &&
                num_groups + num_new_groups > target_size) {
                /* Can't split the group (or the set of groups for
                   this h value) -- would exceed bound on abstract
                   state number.
                */
                goto break_outer_loop;
            }

            // Split into new groups.
            stable = false;

            // The states with the first signature keep the old group. Each
            // further signature gets a new group for all of its states.
            int new_group = signatures[sig_start].group;

            for (int i = sig_start + 1; i < sig_end; ++i) {
                const Signature& prev_sig = signatures[i - 1];
                const Signature& curr_sig = signatures[i];

                assert(prev_sig.group == curr_sig.group);

                if (!are_successors_equivalent(
                        prev_sig.succ_signature,
                        curr_sig.succ_signature)) {
                    if (num_groups == target_size) goto break_outer_loop;
                    new_group = num_groups++;
                }

                state_to_group[curr_sig.state] = new_group;
            }
        }
    }

break_outer_loop:;

    /* Reduce memory pressure before generating the equivalence
       relation since this is one of the code parts relevant to peak
       memory. */
    utils::release_vector_memory(signatures);

    // Generate final result.
    StateEquivalenceRelation equivalence_relation;
    equivalence_relation.resize(num_groups);
    for (int state = 0; state < num_states; ++state) {
        if (const int group = state_to_group[state]; group != -1) {
            assert(group >= 0 && group < num_groups);
            equivalence_relation[group].push_front(state);
        }
    }

    return equivalence_relation;
}

string ShrinkStrategyProbabilisticBisimulation::name() const
{
    return "bisimulation";
}

void ShrinkStrategyProbabilisticBisimulation::dump_strategy_specific_options(
    utils::LogProxy& log) const
{
    if (log.is_at_least_normal()) {
        log.print("At limit: ");
        if (at_limit == AtLimit::RETURN) {
            log.print("return");
        } else if (at_limit == AtLimit::USE_UP) {
            log.print("use up limit");
        } else {
            throw utils::CriticalError("Unknown setting for at_limit.");
        }
        log.println();
    }
}

} // namespace probfd::merge_and_shrink