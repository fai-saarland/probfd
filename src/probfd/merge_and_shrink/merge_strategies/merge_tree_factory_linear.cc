#include "probfd/merge_and_shrink/merge_strategies/merge_tree_factory_linear.h"

#include "probfd/merge_and_shrink/merge_strategies/factor_order_factory.h"

#include "downward/merge_and_shrink/merge_tree.h"

#include "downward/utils/log_proxy.h"

#include <cassert>

using namespace std;
using namespace downward;

namespace probfd::merge_and_shrink::merge_strategies {

using downward::merge_and_shrink::MergeTree;
using downward::merge_and_shrink::MergeTreeNode;

MergeTreeFactoryLinear::MergeTreeFactoryLinear(
    std::shared_ptr<downward::merge_and_shrink::MergeUpdateStrategy>
        merge_update_strategy,
    std::shared_ptr<FactorOrderFactory> factor_order_factory)
    : MergeTreeFactory(std::move(merge_update_strategy))
    , factor_order_factory(std::move(factor_order_factory))
{
}

unique_ptr<MergeTree> MergeTreeFactoryLinear::compute_merge_tree(
    const FactoredTransitionSystem& fts,
    const vector<int>& indices_subset)
{
    /*
     Compute the merge tree, using the transition systems in the order given
     by the factor order.
    */
    FactorOrder order =
        factor_order_factory->create_factor_order(fts, indices_subset);

    assert(!order.done());
    auto* root = new MergeTreeNode(order.next());

    while (!order.done()) {
        auto* right_child = new MergeTreeNode(order.next());
        root = new MergeTreeNode(root, right_child);
    }

    return std::make_unique<MergeTree>(root, merge_update_strategy);
}

string MergeTreeFactoryLinear::name() const
{
    return "linear";
}

void MergeTreeFactoryLinear::dump_tree_specific_options(
    utils::LogProxy& log) const
{
    if (log.is_at_least_normal()) {
        factor_order_factory->dump_options(log);
    }
}

} // namespace probfd::merge_and_shrink