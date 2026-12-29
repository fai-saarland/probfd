#include "probfd_cli/merge_and_shrink/merge_strategies/merge_tree_factory_options.h"

#include "downward/merge_and_shrink/merge_tree.h"

#include "downward/utils/log_proxy.h"

#include "downward_cli/utils/rng_options.h"

#include "language/bindings/argument.h"

using namespace std;
using namespace downward::merge_and_shrink;

using namespace language;
using namespace language::bindings;

namespace probfd::cli::merge_and_shrink::merge_strategies {

ArgumentGroup<std::tuple_size_v<MergeTreeFactoryArgs>>
get_merge_tree_factory_arguments()
{
    return join_arguments(Argument(
        "update_option",
        "When the merge tree is used within another merge strategy, how "
        "should it be updated when a merge different to a merge from the "
        "tree is performed.",
        "downward::merge_and_shrink::use_random()"));
}

} // namespace probfd::cli::merge_and_shrink