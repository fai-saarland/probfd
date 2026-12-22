#include "probfd_cli/merge_and_shrink/merge_strategy_factory_category.h"

#include "language/plugins/plugin.h"
#include "language/plugins/raw_registry.h"

#include "probfd/merge_and_shrink/merge_strategy_factory.h"

using namespace language::plugins;
using namespace probfd::merge_and_shrink;

namespace probfd::cli::merge_and_shrink {

void add_merge_strategy_factory_category(RawRegistry& raw_registry)
{
    auto& category = raw_registry.insert_type_information<MergeStrategyFactory>(
        "PMergeStrategy");
    category.document_synopsis(
        "This page describes the various merge strategies supported "
        "by the planner.");
}

} // namespace probfd::cli::merge_and_shrink
