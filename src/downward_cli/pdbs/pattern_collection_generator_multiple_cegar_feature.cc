#include "downward_cli/pdbs/pattern_collection_generator_multiple_cegar_feature.h"
#include "downward_cli/pdbs/cegar_options.h"
#include "downward_cli/pdbs/pattern_collection_generator_multiple_options.h"
#include "downward_cli/pdbs/utils.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/pdbs/pattern_collection_generator_multiple_cegar.h"

#include "downward/utils/logging.h"

using namespace std;
using namespace downward::utils;
using namespace downward::pdbs;

using namespace downward::cli::pdbs;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class PatternCollectionGeneratorMultipleCegarFeature
    : public SharedFunctionFeature<
          PatternCollectionGenerator,
          construct_shared<
              PatternCollectionGeneratorMultipleCegar,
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
    PatternCollectionGeneratorMultipleCegarFeature()
        : FunctionFeature(
              "multiple_cegar",
              get_multiple_arguments(),
              get_cegar_wildcard_argument())
    {
        document_title("Multiple CEGAR");
        document_synopsis(
            "This pattern collection generator implements the multiple CEGAR "
            "algorithm described in the paper" +
            get_rovner_et_al_reference() +
            "It is an instantiation of the 'multiple algorithm framework'. "
            "To compute a pattern in each iteration, it uses the CEGAR "
            "algorithm "
            "restricted to a single goal variable. See below for descriptions "
            "of "
            "the algorithms.");

        document_cegar_implementation_notes(*this);
        document_multiple_algorithm_implementation_notes(*this);
    }
};
} // namespace

namespace downward::cli::pdbs {

void add_pattern_collection_generator_multiple_cegar_feature(
    RawRegistry& raw_registry)
{
    raw_registry
        .insert_feature_plugin<PatternCollectionGeneratorMultipleCegarFeature>(
            "downward",
            "pdbs");
}

} // namespace downward::cli::pdbs
