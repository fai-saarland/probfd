#include "downward_cli/pdbs/pattern_collection_generator_combo_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/pdbs/pattern_generator_options.h"

#include "downward/pdbs/pattern_collection_generator_combo.h"

using namespace std;
using namespace downward::utils;
using namespace downward::pdbs;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::pdbs::GeneratorArgs;
using downward::cli::pdbs::get_generator_arguments;

namespace {
class PatternCollectionGeneratorComboFeature
    : public SharedFunctionFeature<
          PatternCollectionGenerator,
          construct_shared<
              PatternCollectionGeneratorCombo,
              downward::utils::Verbosity,
              int>> {
public:
    PatternCollectionGeneratorComboFeature()
        : FunctionFeature(
              "combo",
              get_generator_arguments(),
              Argument(
                  "max_states",
                  "maximum abstraction size for combo strategy",
                  "1000000"))
    {
    }
};
} // namespace

namespace downward::cli::pdbs {

void add_pattern_collection_generator_combo_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<PatternCollectionGeneratorComboFeature>(
        "downward",
        "pdbs");
}

} // namespace downward::cli::pdbs
