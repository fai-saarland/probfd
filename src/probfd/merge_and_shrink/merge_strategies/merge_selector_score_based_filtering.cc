#include "probfd/merge_and_shrink/merge_strategies/merge_selector_score_based_filtering.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function.h"

#include "downward/utils/exceptions.h"
#include "downward/utils/log_proxy.h"
#include "downward/views/transform.h"

#include <algorithm>
#include <cassert>
#include <functional>
#include <iostream>

using namespace std;
using namespace downward;

namespace probfd::merge_and_shrink::merge_strategies {

MergeSelectorScoreBasedFiltering::MergeSelectorScoreBasedFiltering(
    std::vector<shared_ptr<MergeScoringFunction>> scoring_functions)
    : merge_scoring_functions(std::move(scoring_functions))
{
}

static vector<pair<int, int>> get_remaining_candidates(
    const vector<pair<int, int>>& merge_candidates,
    const vector<double>& scores)
{
    assert(merge_candidates.size() == scores.size());

    double best_score = std::numeric_limits<double>::infinity();
    for (const double score : scores) {
        if (score < best_score) {
            best_score = score;
        }
    }

    vector<pair<int, int>> result;
    for (size_t i = 0; i < scores.size(); ++i) {
        if (scores[i] == best_score) {
            result.push_back(merge_candidates[i]);
        }
    }

    return result;
}

pair<int, int> MergeSelectorScoreBasedFiltering::select_merge(
    const FactoredTransitionSystem& fts,
    const vector<int>& indices_subset) const
{
    vector<pair<int, int>> merge_candidates =
        compute_merge_candidates(fts, indices_subset);

    for (const auto& scoring_function : merge_scoring_functions) {
        vector<double> scores =
            scoring_function->compute_scores(fts, merge_candidates);
        merge_candidates = get_remaining_candidates(merge_candidates, scores);
        if (merge_candidates.size() == 1) {
            break;
        }
    }

    if (merge_candidates.size() > 1) {
        throw utils::CriticalError(
            "More than one merge candidate remained after computing all "
            "scores! Did you forget to include a uniquely tie-breaking "
            "scoring function, e.g. total_order or single_random?");
    }

    return merge_candidates.front();
}

bool MergeSelectorScoreBasedFiltering::requires_liveness() const
{
    return std::ranges::any_of(
        merge_scoring_functions | downward::views::deref,
        &MergeScoringFunction::requires_liveness);
}

bool MergeSelectorScoreBasedFiltering::requires_goal_distances() const
{
    return std::ranges::any_of(
        merge_scoring_functions | downward::views::deref,
        &MergeScoringFunction::requires_goal_distances);
}

} // namespace probfd::merge_and_shrink