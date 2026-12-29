#include "downward_cli/pdbs/pattern_collection_generator_disjoint_cegar_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "downward_cli/utils/rng_options.h"

#include "downward_cli/pdbs/cegar_options.h"
#include "downward_cli/pdbs/pattern_generator_options.h"
#include "downward_cli/pdbs/utils.h"

#include "downward/pdbs/pattern_collection_generator_disjoint_cegar.h"
#include "downward/utils/durations.h"

using namespace std;
using namespace downward::utils;
using namespace downward::pdbs;

using namespace downward::cli::pdbs;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::pdbs::GeneratorArgs;
using downward::cli::pdbs::get_generator_arguments;

using downward::cli::utils::get_rng_arguments;
using downward::cli::utils::RNGArgs;

namespace {
class PatternCollectionGeneratorDisjointCegarFeature
    : public SharedFunctionFeature<
          PatternCollectionGenerator,
          construct_shared<
              PatternCollectionGeneratorDisjointCegar,
              downward::utils::Verbosity,
              int,
              int,
              FSeconds,
              bool,
              std::shared_ptr<downward::utils::RandomNumberGenerator>>> {
public:
    PatternCollectionGeneratorDisjointCegarFeature()
        : FunctionFeature(
              "disjoint_cegar",
              get_generator_arguments(),
              Argument(
                  "max_pdb_size",
                  "maximum number of states per pattern database (ignored for "
                  "the "
                  "initial collection consisting of a singleton pattern for "
                  "each "
                  "goal "
                  "variable)",
                  "1000000"),
              Argument(
                  "max_collection_size",
                  "maximum number of states in the pattern collection (ignored "
                  "for "
                  "the "
                  "initial collection consisting of a singleton pattern for "
                  "each "
                  "goal "
                  "variable)",
                  "10000000"),
              Argument(
                  "max_time",
                  "maximum time in seconds for this pattern collection "
                  "generator "
                  "(ignored for computing the initial collection consisting of "
                  "a "
                  "singleton pattern for each goal variable)",
                  "infinity"),
              get_cegar_wildcard_argument(),
              get_rng_arguments())
    {
        document_title("Disjoint CEGAR");
        document_synopsis(
            "This pattern collection generator uses the CEGAR algorithm to "
            "compute a pattern for the planning task. See below "
            "for a description of the algorithm and some implementation notes. "
            "The original algorithm (called single CEGAR) is described in the "
            "paper " +
            get_rovner_et_al_reference());

        // TODO: these options could be move to the base class; see issue1022.

        document_cegar_implementation_notes(*this);
    }
};
} // namespace

namespace downward::cli::pdbs {

void add_pattern_collection_generator_disjoint_cegar_feature(Registry& registry)
{
    registry
        .insert_feature_plugin<PatternCollectionGeneratorDisjointCegarFeature>(
            "downward",
            "pdbs");
}

} // namespace downward::cli::pdbs
