#include "downward_cli/merge_and_shrink/shrink_bucket_based_options.h"

#include "language/plugins/plugin.h"

#include "downward_cli/utils/rng_options.h"

using namespace std;

using namespace language;

namespace downward::cli::merge_and_shrink {

void add_shrink_bucket_options_to_feature(plugins::Feature& feature)
{
    utils::add_rng_options_to_feature(feature);
}

} // namespace downward::cli::merge_and_shrink
