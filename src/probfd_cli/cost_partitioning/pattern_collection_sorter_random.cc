#include "probfd_cli/cost_partitioning/pattern_collection_sorter_random.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd/cost_partitioning/pattern_collection_sorter_factory.h"
#include "probfd/cost_partitioning/pattern_collection_sorter_random_factory.h"

#include "downward_cli/utils/rng_options.h"

using namespace downward;
using namespace probfd;
using namespace probfd::cost_partitioning;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {

class PatternCollectionSorterRandomFactoryFeature
    : public SharedFunctionFeature<
          PatternCollectionSorterFactory,
          construct_shared<
              PatternCollectionSorterRandomFactory,
              std::shared_ptr<downward::utils::RandomNumberGenerator>>> {
public:
    PatternCollectionSorterRandomFactoryFeature()
        : FunctionFeature(
              "pattern_collection_sorter_random",
              downward::cli::utils::get_rng_arguments())
    {
        document_title("Random Pattern Collection Sorter");
    }
};
} // namespace

namespace probfd::cli::cost_partitioning {

void add_pattern_collection_sorter_random_feature(RawRegistry& raw_registry)
{
    raw_registry
        .insert_feature_plugin<PatternCollectionSorterRandomFactoryFeature>(
            "probfd",
            "cost_partitioning");
}

} // namespace probfd::cli::cost_partitioning
