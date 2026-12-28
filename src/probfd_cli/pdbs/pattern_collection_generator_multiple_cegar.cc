#include "probfd_cli/pdbs/pattern_collection_generator_multiple_cegar.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd_cli/pdbs/cegar/cegar_options.h"
#include "probfd_cli/pdbs/pattern_collection_generator_multiple_options.h"

#include "probfd/pdbs/pattern_collection_generator_multiple_cegar.h"

using namespace downward;
using namespace utils;

using namespace probfd::cli::pdbs;

using namespace probfd::pdbs;
using namespace probfd::pdbs::cegar;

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
              bool,
              std::shared_ptr<downward::utils::RandomNumberGenerator>,
              probfd::value_t,
              std::shared_ptr<cegar::FlawFindingStrategy>,
              bool>> {
public:
    PatternCollectionGeneratorMultipleCegarFeature()
        : FunctionFeature(
              "multiple_cegar",
              get_multiple_arguments(),
              Argument(
                  "convergence_epsilon",
                  "The tolerance for convergence checks.",
                  "10e-8"),
              Argument(
                  "flaw_strategy",
                  "strategy used to find flaws in a policy",
                  "cegar::pucs_flaw_finder()"),
              get_cegar_wildcard_argument())
    {
    }
};
} // namespace

namespace probfd::cli::pdbs {

void add_pattern_collection_generator_multiple_cegar_feature(
    RawRegistry& raw_registry)
{
    raw_registry
        .insert_feature_plugin<PatternCollectionGeneratorMultipleCegarFeature>(
            "probfd",
            "pdbs");
}

} // namespace probfd::cli::pdbs
