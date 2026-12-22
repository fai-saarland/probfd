#include "downward_cli/merge_and_shrink/shrink_bucket_based_options.h"

#include "language/plugins/plugin.h"

#include "downward_cli/utils/rng_options.h"

using namespace std;

using namespace language;

namespace downward::cli::merge_and_shrink {

plugins::ArgumentGroup<std::tuple_size_v<ShrinkBucketArgs>>
get_shrink_bucket_arguments()
{
    return plugins::join_arguments(utils::get_rng_arguments());
}

} // namespace downward::cli::merge_and_shrink
