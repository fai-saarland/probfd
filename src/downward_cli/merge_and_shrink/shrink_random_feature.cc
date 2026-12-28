#include "downward_cli/merge_and_shrink/shrink_random_feature.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/merge_and_shrink/shrink_bucket_based_options.h"

#include "downward/merge_and_shrink/shrink_random.h"

using namespace std;
using namespace downward::merge_and_shrink;
using namespace downward::utils;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::merge_and_shrink::get_shrink_bucket_arguments;
using downward::cli::merge_and_shrink::ShrinkBucketArgs;

namespace {
class ShrinkRandomFeature
    : public SharedFunctionFeature<
          ShrinkStrategy,
          construct_shared<
              ShrinkRandom,
              std::shared_ptr<downward::utils::RandomNumberGenerator>>> {
public:
    ShrinkRandomFeature()
        : FunctionFeature("shrink_random", get_shrink_bucket_arguments())
    {
        document_title("Random");
        document_synopsis("");
    }
};
} // namespace

namespace downward::cli::merge_and_shrink {

void add_shrink_random_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<ShrinkRandomFeature>(
        "downward",
        "merge_and_shrink");
}

} // namespace downward::cli::merge_and_shrink
