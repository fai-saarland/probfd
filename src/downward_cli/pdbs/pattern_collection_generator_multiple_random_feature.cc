#include "downward_cli/pdbs/pattern_collection_generator_multiple_random_feature.h"
#include "downward_cli/pdbs/pattern_collection_generator_multiple_options.h"
#include "downward_cli/pdbs/random_pattern_options.h"
#include "downward_cli/pdbs/utils.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/pdbs/pattern_collection_generator_multiple_random.h"

using namespace std;
using namespace downward::utils;
using namespace downward::pdbs;

using namespace downward::cli::pdbs;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class PatternCollectionGeneratorMultipleRandomFeature
    : public SharedFunctionFeature<
          PatternCollectionGenerator,
          construct_shared<
              PatternCollectionGeneratorMultipleRandom,
              downward::utils::Verbosity,
              int,
              int,
              downward::utils::FSeconds,
              downward::utils::FSeconds,
              downward::utils::FSeconds,
              double,
              bool,
              std::shared_ptr<downward::utils::RandomNumberGenerator>,
              bool>> {
public:
    PatternCollectionGeneratorMultipleRandomFeature()
        : FunctionFeature(
              "random_patterns",
              get_multiple_arguments(),
              get_random_pattern_bidirectional_argument())
    {
        document_title("Multiple Random Patterns");
        document_synopsis(
            "This pattern collection generator implements the 'multiple "
            "randomized causal graph' (mRCG) algorithm described in "
            "experiments of the paper" +
            get_rovner_et_al_reference() +
            "It is an instantiation of the 'multiple algorithm framework'. "
            "To compute a pattern in each iteration, it uses the random "
            "pattern algorithm, called 'single randomized causal graph' (sRCG) "
            "in the paper. See below for descriptions of the algorithms.");

        document_random_pattern_implementation_notes(*this);
        document_multiple_algorithm_implementation_notes(*this);
    }
};
} // namespace

namespace downward::cli::pdbs {

void add_pattern_collection_generator_multiple_random_feature(
    RawRegistry& raw_registry)
{
    raw_registry
        .insert_feature_plugin<PatternCollectionGeneratorMultipleRandomFeature>(
            "downward",
            "pdbs");
}

} // namespace downward::cli::pdbs
