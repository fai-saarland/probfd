#include "downward_cli/merge_and_shrink/merge_tree_options.h"

#include "language/bindings/argument.h"

#include "downward_cli/utils/rng_options.h"

using namespace std;
using namespace downward::merge_and_shrink;

using namespace language;

using namespace downward::cli::utils;

namespace downward::cli::merge_and_shrink {

bindings::ArgumentGroup<std::tuple_size_v<MergeTreeArgs>>
get_merge_tree_arguments()
{
    return bindings::join_arguments(
        bindings::Argument(
            "tree_update_strategy",
            "When the merge tree is used within another merge strategy, how "
            "should it be updated when a merge different to a merge from the "
            "tree is performed.",
            "downward::merge_and_shrink::use_random()"));
}

} // namespace downward::cli::merge_and_shrink
