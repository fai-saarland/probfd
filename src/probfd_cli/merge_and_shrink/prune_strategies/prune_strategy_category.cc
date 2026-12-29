#include "probfd_cli/merge_and_shrink/prune_strategies/prune_strategy_category.h"

#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/prune_strategies/prune_strategy.h"

using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::prune_strategies;
using namespace language::plugins;

namespace probfd::cli::merge_and_shrink::prune_strategies {

void add_prune_strategy_category(Registry& registry)
{
    auto& category =
        registry.insert_type_information<PruneStrategy>("PruneStrategy");
    category.document_synopsis(
        "This page describes the various pruning strategies "
        "supported by the planner.");
}

} // namespace probfd::cli::merge_and_shrink
