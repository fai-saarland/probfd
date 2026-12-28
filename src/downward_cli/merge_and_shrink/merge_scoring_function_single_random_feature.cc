#include "downward_cli/merge_and_shrink/merge_scoring_function_single_random_feature.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/utils/rng_options.h"

#include "downward/merge_and_shrink/merge_scoring_function_single_random.h"

#include "downward/utils/logging.h"

using namespace std;
using namespace downward::merge_and_shrink;
using namespace downward::utils;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::utils::get_rng_arguments;
using downward::cli::utils::RNGArgs;

namespace {
class MergeScoringFunctionSingleRandomFeature
    : public SharedFunctionFeature<
          MergeScoringFunction,
          construct_shared<
              MergeScoringFunctionSingleRandom,
              std::shared_ptr<downward::utils::RandomNumberGenerator>>> {
public:
    MergeScoringFunctionSingleRandomFeature()
        : FunctionFeature("single_random", get_rng_arguments())
    {
        document_title("Single random");
        document_synopsis(
            "This scoring function assigns exactly one merge "
            "candidate a score of "
            "0, chosen randomly, and infinity to all others.");
    }
};
} // namespace

namespace downward::cli::merge_and_shrink {

void add_merge_scoring_function_single_random_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<MergeScoringFunctionSingleRandomFeature>(
        "downward",
        "merge_and_shrink");
}

} // namespace downward::cli::merge_and_shrink
