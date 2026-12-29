#include "downward_cli/pdbs/pattern_collection_generator_multiple_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"

#include "downward_cli/pdbs/pattern_generator_options.h"

#include "downward_cli/utils/rng_options.h"

#include "downward/utils/log_proxy.h"

using namespace std;

using namespace language;

using downward::cli::utils::get_rng_arguments;

namespace downward::cli::pdbs {

void document_multiple_algorithm_implementation_notes(
    bindings::Feature& feature)
{
    feature.document_note(
        "Short description of the 'multiple algorithm framework'",
        "This algorithm is a general framework for computing a pattern "
        "collection "
        "for a given planning task. It requires as input a method for "
        "computing a "
        "single pattern for the given task and a single goal of the task. The "
        "algorithm works as follows. It first stores the goals of the task in "
        "random order. Then, it repeatedly iterates over all goals and for "
        "each "
        "goal, it uses the given method for computing a single pattern. If the "
        "pattern is new (duplicate detection), it is kept for the final "
        "collection.\n"
        "The algorithm runs until reaching a given time limit. Another "
        "parameter allows "
        "exiting early if no new patterns are found for a certain time "
        "('stagnation'). "
        "Further parameters allow enabling blacklisting for the given pattern "
        "computation "
        "method after a certain time to force some diversification or to "
        "enable said "
        "blacklisting when stagnating.",
        true);
    feature.document_note(
        "Implementation note about the 'multiple algorithm framework'",
        "A difference compared to the original implementation used in the "
        "paper is that the original implementation of stagnation in "
        "the multiple CEGAR/RCG algorithms started counting the time towards "
        "stagnation only after having generated a duplicate pattern. Now, "
        "time towards stagnation starts counting from the start and is reset "
        "to the current time only when having found a new pattern or when "
        "enabling blacklisting.",
        true);
}

bindings::ArgumentGroup<
    std::tuple_size_v<PatternCollectionGeneratorMultipleArgs>>
get_multiple_arguments()
{
    return bindings::join_arguments(
        get_generator_arguments(),
        bindings::Argument(
            "max_pdb_size",
            "maximum number of states for each pattern database, computed "
            "by compute_pattern (possibly ignored by singleton patterns "
            "consisting "
            "of a goal variable)",
            "1'000'000"),
        bindings::Argument(
            "max_collection_size",
            "maximum number of states in all pattern databases of the "
            "collection (possibly ignored, see max_pdb_size)",
            "10'000'000"),
        bindings::Argument(
            "pattern_generation_max_time",
            "maximum time in seconds for each call to the algorithm for "
            "computing a single pattern",
            "infinity"),
        bindings::Argument(
            "total_max_time",
            "maximum time in seconds for this pattern collection generator. "
            "It will always execute at least one iteration, i.e., call the "
            "algorithm for computing a single pattern at least once.",
            "100.0"),
        bindings::Argument(
            "stagnation_limit",
            "maximum time in seconds this pattern generator is allowed to run "
            "without generating a new pattern. It terminates prematurely if "
            "this "
            "limit is hit unless enable_blacklist_on_stagnation is enabled.",
            "20.0"),
        bindings::Argument(
            "blacklist_trigger_percentage",
            "percentage of total_max_time after which blacklisting is enabled",
            "0.75"),
        bindings::Argument(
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
        get_rng_arguments());
}

} // namespace downward::cli::pdbs
