#include "probfd/merge_and_shrink/merge_strategies/merge_strategy_stateless.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_selector.h"

using namespace std;

namespace probfd::merge_and_shrink::merge_strategies {

MergeStrategyStateless::MergeStrategyStateless(
    const shared_ptr<MergeSelector>& merge_selector)
    : merge_selector(merge_selector)
{
}

pair<int, int>
MergeStrategyStateless::get_next(const FactoredTransitionSystem& fts)
{
    return merge_selector->select_merge(fts);
}

} // namespace probfd::merge_and_shrink