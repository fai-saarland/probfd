
#ifndef PROBFD_CLI_MERGE_AND_SHRINK_SHRINK_STRATEGIES_SHRINK_STRATEGY_BUCKET_BASED_OPTIONS_H
#define PROBFD_CLI_MERGE_AND_SHRINK_SHRINK_STRATEGIES_SHRINK_STRATEGY_BUCKET_BASED_OPTIONS_H

#include "language/bindings/argument.h"

#include "downward/utils/logging.h"

#include <tuple>

namespace downward::utils {
class RandomNumberGenerator;
}

namespace probfd::cli::merge_and_shrink::shrink_strategies {

using BucketBasedShrinkArgs =
    std::tuple<std::shared_ptr<downward::utils::RandomNumberGenerator>>;

extern language::bindings::ArgumentGroup<
    std::tuple_size_v<BucketBasedShrinkArgs>>
get_bucket_based_shrink_arguments();

} // namespace probfd::cli::merge_and_shrink::shrink_strategies

#endif
