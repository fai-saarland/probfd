#include "downward_cli/pdbs/pattern_generator_cegar_feature.h"

#include "downward_cli/pdbs/cegar_options.h"
#include "downward_cli/pdbs/pattern_generator_options.h"
#include "downward_cli/pdbs/utils.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "downward_cli/utils/rng_options.h"

#include "downward/pdbs/pattern_generator_cegar.h"

#include "downward/utils/durations.h"
#include "downward/utils/verbosity.h"

using namespace std;
using namespace downward::utils;
using namespace downward::pdbs;

using namespace downward::cli::pdbs;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::utils::get_rng_arguments;
using downward::cli::utils::RNGArgs;

namespace {
class PatternGeneratorCEGARFeature
    : public SharedFunctionFeature<
          PatternGenerator,
          construct_shared<
              PatternGeneratorCEGAR,
              downward::utils::Verbosity,
              int,
              FSeconds,
              bool,
              std::shared_ptr<downward::utils::RandomNumberGenerator>>> {
public:
    PatternGeneratorCEGARFeature()
        : FunctionFeature(
              "cegar_pattern",
              get_generator_arguments(),
              Argument(
                  "max_pdb_size",
                  "maximum number of states in the final pattern database "
                  "(possibly "
                  "ignored by a singleton pattern consisting of a single goal "
                  "variable)",
                  "1000000"),
              Argument(
                  "max_time",
                  "maximum time in seconds for the pattern generation",
                  "infinity"),
              get_cegar_wildcard_argument(),
              get_rng_arguments())
    {
        document_title("CEGAR");
        document_synopsis(
            "This pattern generator uses the CEGAR algorithm restricted to a "
            "random single goal of the task to compute a pattern. See below "
            "for a description of the algorithm and some implementation notes. "
            "The original algorithm (called single CEGAR) is described in the "
            "paper " +
            get_rovner_et_al_reference());

        document_cegar_implementation_notes(*this);
    }
};
} // namespace

namespace downward::cli::pdbs {

void add_pattern_generator_cegar_feature(Registry& registry)
{
    registry.insert_feature_plugin<PatternGeneratorCEGARFeature>(
        "downward",
        "pdbs");
}

} // namespace downward::cli::pdbs
