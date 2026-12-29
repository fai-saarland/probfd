#include "probfd/merge_and_shrink/merge_strategies/merge_strategy_factory_precomputed.h"

#include "probfd/merge_and_shrink/factored_transition_system.h"
#include "probfd/merge_and_shrink/merge_strategies/merge_strategy_precomputed.h"
#include "probfd/merge_and_shrink/merge_strategies/merge_tree_factory.h"

#include "downward/merge_and_shrink/merge_tree.h"

using namespace std;
using namespace downward;

namespace probfd::merge_and_shrink::merge_strategies {

MergeStrategyFactoryPrecomputed::MergeStrategyFactoryPrecomputed(
    utils::Verbosity verbosity,
    std::shared_ptr<MergeTreeFactory> merge_tree_factory)
    : MergeStrategyFactory(verbosity)
    , merge_tree_factory(std::move(merge_tree_factory))
{
}

unique_ptr<MergeStrategy>
MergeStrategyFactoryPrecomputed::compute_merge_strategy(
    const FactoredTransitionSystem& fts)
{
    vector<int> factors;
    factors.reserve(fts.get_num_active_entries());
    for (const int factor : fts) factors.push_back(factor);

    return std::make_unique<MergeStrategyPrecomputed>(
        merge_tree_factory->compute_merge_tree(fts, factors));
}

bool MergeStrategyFactoryPrecomputed::requires_liveness() const
{
    return merge_tree_factory->requires_liveness();
}

bool MergeStrategyFactoryPrecomputed::requires_goal_distances() const
{
    return merge_tree_factory->requires_goal_distances();
}

string MergeStrategyFactoryPrecomputed::name() const
{
    return "precomputed";
}

void MergeStrategyFactoryPrecomputed::dump_strategy_specific_options() const
{
    if (log.is_at_least_normal()) {
        merge_tree_factory->dump_options(log);
    }
}

} // namespace probfd::merge_and_shrink