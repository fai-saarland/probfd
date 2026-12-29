#include "probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_options.h"

#include "language/bindings/argument.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_order.h"

#include "downward_cli/utils/logging_options.h"

using namespace std;
using namespace downward;

using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::merge_strategies;

using namespace language;
using namespace language::bindings;

namespace probfd::cli::merge_and_shrink::merge_strategies {

ArgumentGroup<std::tuple_size_v<MergeStrategySCCsArgs>>
get_merge_strategy_sccs_arguments()
{
    return join_arguments(Argument(
        "order_of_sccs",
        "how the SCCs should be ordered",
        "probfd::merge_and_shrink::OrderOfSCCs::topological"));
}

} // namespace probfd::cli::merge_and_shrink
