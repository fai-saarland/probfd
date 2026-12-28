#ifndef DOWNWARD_PLUGINS_MERGE_AND_SHRINK_SHRINK_BUCKET_BASED_H
#define DOWNWARD_PLUGINS_MERGE_AND_SHRINK_SHRINK_BUCKET_BASED_H

#include "language/bindings/argument.h"

#include <memory>
#include <tuple>

namespace downward::utils {
class RandomNumberGenerator;
}

namespace downward::cli::merge_and_shrink {

using ShrinkBucketArgs =
    std::tuple<std::shared_ptr<downward::utils::RandomNumberGenerator>>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<ShrinkBucketArgs>>
get_shrink_bucket_arguments();

} // namespace downward::cli::merge_and_shrink

#endif
