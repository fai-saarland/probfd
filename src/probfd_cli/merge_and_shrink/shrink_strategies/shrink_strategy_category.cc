#include "probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_category.h"

#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/shrink_strategies/shrink_strategy.h"

using namespace language::plugins;
using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::shrink_strategies;

namespace probfd::cli::merge_and_shrink::shrink_strategies {

void add_shrink_strategy_category(Registry& registry)
{
    auto& category =
        registry.insert_type_information<ShrinkStrategy>("PShrinkStrategy");
    category.document_synopsis(
        "This page describes the various shrink strategies supported "
        "by the planner.");
}

} // namespace probfd::cli::merge_and_shrink
