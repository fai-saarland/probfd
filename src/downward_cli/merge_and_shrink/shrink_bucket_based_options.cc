#include "downward_cli/merge_and_shrink/shrink_bucket_based_options.h"

#include "language/bindings/argument.h"

#include "downward_cli/utils/rng_options.h"

using namespace std;

using namespace language;

namespace downward::cli::merge_and_shrink {

bindings::ArgumentGroup<std::tuple_size_v<ShrinkBucketArgs>>
get_shrink_bucket_arguments()
{
    return bindings::join_arguments(utils::get_rng_arguments());
}

} // namespace downward::cli::merge_and_shrink
