#include "downward_cli/pdbs/pattern_generator_greedy_feature.h"

#include "downward_cli/pdbs/pattern_generator_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/pdbs/pattern_generator_greedy.h"

using namespace std;
using namespace downward::utils;
using namespace downward::pdbs;

using namespace downward::cli::pdbs;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class PatternGeneratorGreedyFeature
    : public SharedFunctionFeature<
          PatternGenerator,
          construct_shared<
              PatternGeneratorGreedy,
              downward::utils::Verbosity,
              int>> {
public:
    PatternGeneratorGreedyFeature()
        : FunctionFeature(
              "greedy",
              get_generator_arguments(),
              Argument(
                  "max_states",
                  "maximal number of abstract states in the pattern database.",
                  "1000000"))
    {
    }
};
} // namespace

namespace downward::cli::pdbs {

void add_pattern_generator_greedy_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<PatternGeneratorGreedyFeature>(
        "downward",
        "pdbs");
}

} // namespace downward::cli::pdbs
