#include "probfd_cli/pdbs/pattern_collection_generator_hillclimbing.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "downward_cli/utils/rng_options.h"

#include "probfd_cli/pdbs/pattern_collection_generator_options.h"

#include "probfd/pdbs/pattern_collection_generator_hillclimbing.h"

#include "downward/utils/durations.h"
#include "downward/utils/rng_options.h"

using namespace downward;
using namespace utils;

using namespace probfd::cli::pdbs;
using namespace probfd::pdbs;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::utils::get_rng_arguments;
using downward::cli::utils::RNGArgs;

namespace {
class PatternCollectionGeneratorHillclimbingFeature
    : public SharedFunctionFeature<
          PatternCollectionGenerator,
          construct_shared<
              PatternCollectionGeneratorHillclimbing,
              downward::utils::Verbosity,
              std::shared_ptr<PatternCollectionGenerator>,
              std::shared_ptr<SubCollectionFinderFactory>,
              int,
              int,
              int,
              int,
              int,
              utils::FSeconds,
              std::shared_ptr<downward::utils::RandomNumberGenerator>>> {
public:
    PatternCollectionGeneratorHillclimbingFeature()
        : FunctionFeature(
              "hillclimbing_probabilistic",
              get_pattern_collection_generator_arguments(),
              Argument(
                  "initial_generator",
                  "generator for the initial pattern database ",
                  "systematic(pattern_max_size=1)"),
              Argument(
                  "subcollection_finder_factory",
                  "The subcollection finder factory.",
                  "additive_max_orthogonality_factory()"),
              Argument(
                  "pdb_max_size",
                  "maximal number of states per pattern database ",
                  "2'000'000"),
              Argument(
                  "collection_max_size",
                  "maximal number of states in the pattern collection",
                  "10'000'000"),
              Argument(
                  "search_space_max_size",
                  "maximal number of states in the pattern search space",
                  "30'000'000"),
              Argument(
                  "num_samples",
                  "number of samples (random states) on which to evaluate each "
                  "candidate pattern collection",
                  "1000"),
              Argument(
                  "min_improvement",
                  "minimum number of samples on which a candidate pattern "
                  "collection must improve on the current one to be considered "
                  "as the next pattern collection ",
                  "10"),
              Argument(
                  "max_time",
                  "maximum time in seconds for improving the initial pattern "
                  "collection via hill climbing. If set to 0, no hill climbing "
                  "is performed at all. Note that this limit only affects hill "
                  "climbing. Use max_time_dominance_pruning to limit the time "
                  "spent for pruning dominated patterns.",
                  "infinity"),
              get_rng_arguments())
    {
    }
};
} // namespace

namespace probfd::cli::pdbs {

void add_pattern_collection_generator_hillclimbing_feature(Registry& registry)
{
    registry
        .insert_feature_plugin<PatternCollectionGeneratorHillclimbingFeature>(
            "probfd",
            "pdbs");
}

} // namespace probfd::cli::pdbs
