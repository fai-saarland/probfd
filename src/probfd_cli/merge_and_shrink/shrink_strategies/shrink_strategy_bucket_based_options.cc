#include "probfd_cli/merge_and_shrink/shrink_strategies/shrink_strategy_bucket_based_options.h"

#include "downward/utils/log_proxy.h"
#include "downward/utils/rng.h"
#include "downward/utils/rng_options.h"

#include "downward_cli/utils/rng_options.h"

#include <cassert>
#include <iostream>
#include <vector>

using namespace std;

using namespace language;
using namespace language::bindings;

namespace probfd::cli::merge_and_shrink::shrink_strategies {

ArgumentGroup<std::tuple_size_v<BucketBasedShrinkArgs>>
get_bucket_based_shrink_arguments()
{
    return join_arguments(downward::cli::utils::get_rng_arguments());
}

} // namespace probfd::cli::merge_and_shrink