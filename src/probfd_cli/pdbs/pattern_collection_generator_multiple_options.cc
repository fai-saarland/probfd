#include "probfd_cli/pdbs/pattern_collection_generator_multiple_options.h"

#include "language/bindings/argument.h"

#include "downward_cli/utils/rng_options.h"

#include "probfd_cli/pdbs/pattern_collection_generator_options.h"

#include "downward/utils/rng_options.h"

using namespace std;
using namespace downward;

using namespace language;
using namespace language::bindings;

using downward::cli::utils::get_rng_arguments;

namespace probfd::cli::pdbs {

ArgumentGroup<std::tuple_size_v<PatternCollectionGeneratorMultipleArgs>>
get_multiple_arguments()
{
    return join_arguments(
        get_pattern_collection_generator_arguments(),
        Argument(
            "max_pdb_size",
            "maximum number of states for each pattern database, computed "
            "by compute_pattern (possibly ignored by singleton patterns "
            "consisting "
            "of a goal variable)",
            "1'000'000"),
        Argument(
            "max_collection_size",
            "maximum number of states in all pattern databases of the "
            "collection (possibly ignored, see max_pdb_size)",
            "10'000'000"),
        Argument(
            "pattern_generation_max_time",
            "maximum time in seconds for each call to the algorithm for "
            "computing a single pattern",
            "infinity"),
        Argument(
            "total_max_time",
            "maximum time in seconds for this pattern collection generator. "
            "It will always execute at least one iteration, i.e., call the "
            "algorithm for computing a single pattern at least once.",
            "100.0"),
        Argument(
            "stagnation_limit",
            "maximum time in seconds this pattern generator is allowed to run "
            "without generating a new pattern. It terminates prematurely if "
            "this "
            "limit is hit unless enable_blacklist_on_stagnation is enabled.",
            "20.0"),
        Argument(
            "blacklist_trigger_percentage",
            "percentage of total_max_time after which blacklisting is enabled",
            "0.75"),
        Argument(
            "enable_blacklist_on_stagnation",
            "if true, blacklisting is enabled when stagnation_limit is hit "
            "for the first time (unless it was already enabled due to "
            "blacklist_trigger_percentage) and pattern generation is "
            "terminated "
            "when stagnation_limit is hit for the second time. If false, "
            "pattern "
            "generation is terminated already the first time stagnation_limit "
            "is "
            "hit.",
            "true"),
        Argument(
            "use_saturated_costs",
            "if true, saturated cost partitioning is used to combine the "
            "generated "
            "patterns. In each iteration, costs are decreased by the minimum "
            "saturated cost function of the most recently constructed PDB and "
            "the "
            "algorithm continues with the remaining costs. If false, the "
            "maximum "
            "PDB estimate is used.",
            "true"),
        get_rng_arguments());
}

} // namespace probfd::cli::pdbs
