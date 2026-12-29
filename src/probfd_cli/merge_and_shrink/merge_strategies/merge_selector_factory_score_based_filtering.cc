#include "probfd_cli/merge_and_shrink/merge_strategies/merge_selector_factory_score_based_filtering.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_selector_factory_score_based_filtering.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory.h"

using namespace std;
using namespace downward;
using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::merge_strategies;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class MergeSelectorScoreBasedFilteringFeature
    : public SharedFunctionFeature<
          MergeSelectorFactory,
          construct_shared<
              MergeSelectorFactoryScoreBasedFiltering,
              std::vector<std::shared_ptr<MergeScoringFunctionFactory>>>> {
public:
    MergeSelectorScoreBasedFilteringFeature()
        : FunctionFeature(
              "score_based_filtering",
              Argument(
                  "scoring_functions",
                  "The list of scoring functions used to compute scores for "
                  "candidates."))
    {
        document_title("Score based filtering merge selector");
        document_synopsis(
            "This merge selector has a list of scoring "
            "functions, which are used "
            "iteratively to compute scores for merge candidates, "
            "keeping the best "
            "ones (with minimal scores) until only one is left.");
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink::merge_strategies {

void add_merge_selector_score_based_filtering_feature(Registry& registry)
{
    registry.insert_feature_plugin<MergeSelectorScoreBasedFilteringFeature>(
        "probfd",
        "merge_and_shrink");
}

} // namespace probfd::cli::merge_and_shrink
