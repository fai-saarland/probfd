#include "downward_cli/pdbs/pattern_generator_random_feature.h"

#include "downward_cli/pdbs/pattern_generator_options.h"
#include "downward_cli/pdbs/random_pattern_options.h"
#include "downward_cli/pdbs/utils.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "downward_cli/utils/rng_options.h"

#include "downward/pdbs/pattern_generator_random.h"
#include "downward/utils/durations.h"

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
class PatternGeneratorRandomFeature
    : public SharedFunctionFeature<
          PatternGenerator,
          construct_shared<
              PatternGeneratorRandom,
              downward::utils::Verbosity,
              int,
              downward::utils::FSeconds,
              bool,
              std::shared_ptr<downward::utils::RandomNumberGenerator>>> {
public:
    PatternGeneratorRandomFeature()
        : FunctionFeature(
              "random_pattern",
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
              get_random_pattern_bidirectional_argument(),
              get_rng_arguments())
    {
        document_title("Random Pattern");
        document_synopsis(
            "This pattern generator implements the 'single randomized "
            "causal graph' algorithm described in experiments of the the "
            "paper" +
            get_rovner_et_al_reference() +
            "See below for a description of the algorithm and some "
            "implementation "
            "notes.");

        document_random_pattern_implementation_notes(*this);
    }
};

} // namespace

namespace downward::cli::pdbs {

void add_pattern_generator_random_feature(Registry& registry)
{
    registry.insert_feature_plugin<PatternGeneratorRandomFeature>(
        "downward",
        "pdbs");
}

} // namespace downward::cli::pdbs
