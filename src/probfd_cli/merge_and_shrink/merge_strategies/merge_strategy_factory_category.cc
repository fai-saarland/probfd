#include "probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_category.h"

#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_strategy_factory.h"

using namespace language::plugins;
using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::merge_strategies;

namespace probfd::cli::merge_and_shrink::merge_strategies {

void add_merge_strategy_factory_category(Registry& registry)
{
    auto& category = registry.insert_type_information<MergeStrategyFactory>(
        "PMergeStrategy");
    category.document_synopsis(
        "This page describes the various merge strategies supported "
        "by the planner.");
}

} // namespace probfd::cli::merge_and_shrink
