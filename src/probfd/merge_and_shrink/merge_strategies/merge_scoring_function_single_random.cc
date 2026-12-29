#include <utility>

#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function_single_random.h"

#include "probfd/merge_and_shrink/types.h"

#include "downward/utils/log_proxy.h"
#include "downward/utils/rng.h"
#include "downward/utils/rng_options.h"

using namespace std;
using namespace downward;

namespace probfd::merge_and_shrink::merge_strategies {

MergeScoringFunctionSingleRandom::MergeScoringFunctionSingleRandom(
    std::shared_ptr<utils::RandomNumberGenerator> rng)
    : rng(std::move(rng))
{
}

vector<double> MergeScoringFunctionSingleRandom::compute_scores(
    const FactoredTransitionSystem&,
    const vector<pair<int, int>>& merge_candidates)
{
    const int chosen_index = rng->random(merge_candidates.size());

    vector<double> scores;
    scores.reserve(merge_candidates.size());

    for (size_t candidate_index = 0; candidate_index != merge_candidates.size();
         ++candidate_index) {
        scores.push_back(
            std::cmp_equal(candidate_index, chosen_index)
                ? 0.0
                : std::numeric_limits<double>::infinity());
    }

    return scores;
}

} // namespace probfd::merge_and_shrink