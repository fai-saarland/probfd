#include "downward_cli/merge_and_shrink/merge_selector_score_based_filtering_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/merge_and_shrink/merge_selector_score_based_filtering.h"

using namespace std;
using namespace downward::utils;
using namespace downward::merge_and_shrink;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class MergeSelectorScoreBasedFilteringFeature
    : public SharedFunctionFeature<
          MergeSelector,
          make_shared_from_arg_tuples<
              MergeSelectorScoreBasedFiltering,
              std::vector<shared_ptr<MergeScoringFunction>>>> {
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

namespace downward::cli::merge_and_shrink {

void add_merge_selector_score_based_filtering_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<MergeSelectorScoreBasedFilteringFeature>(
        "downward",
        "merge_and_shrink");
}

} // namespace downward::cli::merge_and_shrink
