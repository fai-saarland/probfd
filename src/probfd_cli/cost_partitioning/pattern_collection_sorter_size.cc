#include "probfd_cli/cost_partitioning/pattern_collection_sorter_size.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd/cost_partitioning/pattern_collection_sorter_size_factory.h"

#include "downward_cli/utils/rng_options.h"

using namespace downward;
using namespace probfd;
using namespace probfd::cost_partitioning;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {

class PatternCollectionSorterSizeAscendingFactoryFeature
    : public SharedFunctionFeature<
          PatternCollectionSorterFactory,
          create_pattern_collection_sorter_size_ascending_factory> {
public:
    PatternCollectionSorterSizeAscendingFactoryFeature()
        : FunctionFeature("pattern_collection_sorter_size_ascending")
    {
        document_title("Ascending Size Pattern Collection Sorter");
    }
};

class PatternCollectionSorterSizeDescendingFactoryFeature
    : public SharedFunctionFeature<
          PatternCollectionSorterFactory,
          create_pattern_collection_sorter_size_descending_factory> {
public:
    PatternCollectionSorterSizeDescendingFactoryFeature()
        : FunctionFeature("pattern_collection_sorter_size_descending")
    {
        document_title("Descending Size Pattern Collection Sorter");
    }
};

} // namespace

namespace probfd::cli::cost_partitioning {

void add_pattern_collection_sorter_size_features(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<
        PatternCollectionSorterSizeAscendingFactoryFeature>(
        "probfd",
        "cost_partitioning");
    raw_registry.insert_feature_plugin<
        PatternCollectionSorterSizeDescendingFactoryFeature>(
        "probfd",
        "cost_partitioning");
}

} // namespace probfd::cli::cost_partitioning
