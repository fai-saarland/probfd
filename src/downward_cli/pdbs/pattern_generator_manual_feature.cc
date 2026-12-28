#include "downward_cli/pdbs/pattern_generator_manual_feature.h"

#include "downward_cli/pdbs/pattern_generator_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/pdbs/pattern_generator_manual.h"

using namespace std;
using namespace downward::utils;
using namespace downward::pdbs;

using namespace downward::cli::pdbs;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class PatternGeneratorManualFeature
    : public SharedFunctionFeature<
          PatternGenerator,
          construct_shared<
              PatternGeneratorManual,
              downward::utils::Verbosity,
              std::vector<int>>> {
public:
    PatternGeneratorManualFeature()
        : FunctionFeature(
              "manual_pattern",
              get_generator_arguments(),
              Argument(
                  "pattern",
                  "list of variable numbers of the planning task that should "
                  "be used "
                  "as "
                  "pattern."))
    {
    }
};
} // namespace

namespace downward::cli::pdbs {

void add_pattern_generator_manual_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<PatternGeneratorManualFeature>(
        "downward",
        "pdbs");
}

} // namespace downward::cli::pdbs
