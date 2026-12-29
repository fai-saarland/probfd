#include "probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_order.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_strategy_factory_sccs_order.h"

#include "language/plugins/registry.h"

using namespace std;
using namespace downward;
using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::merge_strategies;

using namespace language;
using namespace language::plugins;

namespace probfd::cli::merge_and_shrink::merge_strategies {

void add_merge_strategy_factory_sccs_order(Registry& registry)
{
    registry.insert_enum_information<OrderOfSCCs>(
        {"probfd", "merge_and_shrink", "OrderOfSCCs"},
        {{"topological",
          "according to the topological ordering of the directed graph "
          "where each obtained SCC is a 'supervertex'"},
         {"reverse_topological",
          "according to the reverse topological ordering of the directed "
          "graph where each obtained SCC is a 'supervertex'"},
         {"decreasing",
          "biggest SCCs first, using 'topological' as tie-breaker"},
         {"increasing",
          "smallest SCCs first, using 'topological' as tie-breaker"}});
}

} // namespace probfd::cli::merge_and_shrink
