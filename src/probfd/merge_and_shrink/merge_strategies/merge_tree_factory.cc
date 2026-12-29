#include "probfd/merge_and_shrink/merge_strategies/merge_tree_factory.h"

#include "downward/merge_and_shrink/merge_tree.h"

#include "downward/utils/log_proxy.h"

#include <iostream>

using namespace std;
using namespace downward;

namespace probfd::merge_and_shrink::merge_strategies {

MergeTreeFactory::MergeTreeFactory(
    std::shared_ptr<downward::merge_and_shrink::MergeUpdateStrategy>
        merge_update_strategy)
    : merge_update_strategy(std::move(merge_update_strategy))
{
}

void MergeTreeFactory::dump_options(utils::LogProxy& log) const
{
    log.println("Merge tree options:");
    log.println("Type: {}", name());
    log.print("Update option: ");
    merge_update_strategy->dump_options(log);
    log.println();
    dump_tree_specific_options(log);
}

} // namespace probfd::merge_and_shrink::merge_strategies