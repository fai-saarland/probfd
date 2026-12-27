#include "downward_cli/merge_and_shrink/merge_tree_factory_category.h"

#include "downward_cli/utils/rng_options.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/merge_and_shrink/merge_tree.h"
#include "downward/merge_and_shrink/merge_tree_factory.h"

#include "downward/utils/markup.h"
#include "downward/utils/rng.h"

using namespace downward::merge_and_shrink;
using namespace downward::utils;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace downward::cli::merge_and_shrink {

namespace {
class MergeUpdateStrategyUseFirstFeature
    : public SharedFunctionFeature<
          MergeUpdateStrategy,
          create_merge_update_strategy_use_first> {
public:
    MergeUpdateStrategyUseFirstFeature()
        : FunctionFeature("use_first")
    {
        document_title("First node survives");
    }
};

class MergeUpdateStrategyUseSecondFeature
    : public SharedFunctionFeature<
          MergeUpdateStrategy,
          create_merge_update_strategy_use_second> {
public:
    MergeUpdateStrategyUseSecondFeature()
        : FunctionFeature("use_second")
    {
        document_title("Second node survives");
    }
};

class MergeUpdateStrategyUseRandomFeature
    : public SharedFunctionFeature<
          MergeUpdateStrategy,
          create_merge_update_strategy_use_random> {
public:
    MergeUpdateStrategyUseRandomFeature()
        : FunctionFeature("use_random", utils::get_rng_arguments())
    {
        document_title("Random node survives");
    }
};
} // namespace

void add_merge_tree_categories(RawRegistry& raw_registry)
{
    auto& category =
        raw_registry.insert_type_information<MergeTreeFactory>("MergeTree");
    category.document_synopsis(
        "This page describes the available merge trees that can be used to "
        "precompute a merge strategy, either for the entire task or a "
        "given "
        "subset of transition systems of a given factored transition "
        "system.\n"
        "Merge trees are typically used in the merge strategy of type "
        "'precomputed', but they can also be used as fallback merge "
        "strategies in "
        "'combined' merge strategies.");

    auto& update_category =
        raw_registry.insert_type_information<MergeUpdateStrategy>(
            "MergeUpdateStrategy");
    update_category.document_synopsis(
        "The merge update strategy controls which merge tree nodes "
        "survives when two siblings are merged.");

    raw_registry.insert_feature_plugin<MergeUpdateStrategyUseFirstFeature>(
        "downward",
        "merge_and_shrink");
    raw_registry.insert_feature_plugin<MergeUpdateStrategyUseSecondFeature>(
        "downward",
        "merge_and_shrink");
    raw_registry.insert_feature_plugin<MergeUpdateStrategyUseRandomFeature>(
        "downward",
        "merge_and_shrink");
}

} // namespace downward::cli::merge_and_shrink
