#include "probfd_cli/merge_and_shrink/merge_strategies/merge_scoring_function_factory_single_random.h"

#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "downward_cli/utils/rng_options.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory_single_random.h"

#include "downward/utils/log_proxy.h"

using namespace std;
using namespace downward;
using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::merge_strategies;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class MergeScoringFunctionSingleRandomFeature
    : public SharedFunctionFeature<
          MergeScoringFunctionFactory,
          construct_shared<
              MergeScoringFunctionFactorySingleRandom,
              std::shared_ptr<downward::utils::RandomNumberGenerator>>> {
public:
    MergeScoringFunctionSingleRandomFeature()
        : FunctionFeature(
              "single_random",
              downward::cli::utils::get_rng_arguments())
    {
        document_title("Single random");
        document_synopsis(
            "This scoring function assigns exactly one merge "
            "candidate a score of "
            "0, chosen randomly, and infinity to all others.");
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink::merge_strategies {

void add_merge_scoring_function_single_random_feature(Registry& registry)
{
    registry.insert_feature_plugin<MergeScoringFunctionSingleRandomFeature>(
        "probfd",
        "merge_and_shrink");
}

} // namespace probfd::cli::merge_and_shrink
