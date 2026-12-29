#include "probfd_cli/pdbs/pattern_collection_generator_disjoint_cegar.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "downward_cli/utils/logging_options.h"
#include "downward_cli/utils/rng_options.h"

#include "probfd_cli/pdbs/cegar/cegar_options.h"
#include "probfd_cli/pdbs/pattern_collection_generator_options.h"

#include "probfd/pdbs/pattern_collection_generator_disjoint_cegar.h"

#include "downward/utils/durations.h"
#include "downward/utils/rng_options.h"

using namespace std;

using namespace downward;
using namespace utils;

using namespace probfd;
using namespace probfd::pdbs;
using namespace probfd::pdbs::cegar;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::utils::get_log_arguments;

using downward::cli::utils::get_rng_arguments;
using downward::cli::utils::RNGArgs;

using namespace probfd::cli::pdbs;

namespace {

ArgumentGroup<7> get_pattern_collection_generator_cegar_arguments()
{
    return join_arguments(
        Argument(
            "single_goal",
            "whether to compute only a single abstraction from a random goal",
            "false"),
        Argument(
            "max_pdb_size",
            "maximum allowed number of states in a pdb (not applied to initial "
            "goal variable pattern(s))",
            "1000000"),
        Argument(
            "max_collection_size",
            "limit for the total number of PDB entries across all PDBs (not "
            "applied to initial goal variable pattern(s))",
            "infinity"),
        Argument(
            "max_time",
            "maximum time in seconds for CEGAR pattern generation. "
            "This includes the creation of the initial PDB collection"
            " as well as the creation of the correlation matrix.",
            "infinity"),
        Argument(
            "subcollection_finder_factory",
            "The subcollection finder factory.",
            "finder_trivial_factory()"),
        Argument(
            "flaw_strategy",
            "strategy used to find flaws in a policy",
            "cegar::pucs_flaw_finder()"),
        get_cegar_wildcard_argument());
}

class PatternCollectionGeneratorDisjointCEGARFeature
    : public SharedFunctionFeature<
          PatternCollectionGenerator,
          construct_shared<
              PatternCollectionGeneratorDisjointCegar,
              downward::utils::Verbosity,
              value_t,
              bool,
              int,
              int,
              utils::FSeconds,
              std::shared_ptr<SubCollectionFinderFactory>,
              std::shared_ptr<FlawFindingStrategy>,
              bool,
              std::shared_ptr<downward::utils::RandomNumberGenerator>>> {
public:
    PatternCollectionGeneratorDisjointCEGARFeature()
        : FunctionFeature(
              "disjoint_cegar",
              get_pattern_collection_generator_arguments(),
              Argument(
                  "convergence_epsilon",
                  "The tolerance for convergence checks.",
                  "10e-4"),
              get_pattern_collection_generator_cegar_arguments(),
              get_rng_arguments())
    {
    }
};
} // namespace

namespace probfd::cli::pdbs {

void add_pattern_collection_generator_disjoint_cegar_feature(Registry& registry)
{
    registry
        .insert_feature_plugin<PatternCollectionGeneratorDisjointCEGARFeature>(
            "probfd",
            "pdbs");
}

} // namespace probfd::cli::pdbs
