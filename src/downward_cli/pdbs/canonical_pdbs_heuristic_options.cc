#include "downward_cli/pdbs/canonical_pdbs_heuristic_options.h"

#include "language/plugins/plugin.h"

#include "downward/pdbs/canonical_pdbs_heuristic.h"

using namespace std;
using namespace downward::pdbs;

using namespace language;

namespace downward::cli::pdbs {

plugins::ArgumentGroup<std::tuple_size_v<CanonicalPDBsArgs>>
get_canonical_pdbs_arguments()
{
    return plugins::join_arguments(
        plugins::Argument(
            "max_time_dominance_pruning",
            "The maximum time in seconds spent on dominance pruning. Using 0.0 "
            "turns off dominance pruning. Dominance pruning excludes patterns "
            "and additive subsets that will never contribute to the heuristic "
            "value because there are dominating subsets in the collection.",
            "infinity"));
}

} // namespace downward::cli::pdbs
