#include "probfd_cli/cartesian_abstractions/adaptive_flaw_generator.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd/cartesian_abstractions/adaptive_flaw_generator.h"

using namespace downward;
using namespace utils;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using namespace probfd::cartesian_abstractions;

namespace {
class AdaptiveFlawGeneratorFactoryFeature
    : public SharedFunctionFeature<
          FlawGeneratorFactory,
          make_shared_from_arg_tuples<
              AdaptiveFlawGeneratorFactory,
              std::vector<std::shared_ptr<FlawGeneratorFactory>>>> {
public:
    AdaptiveFlawGeneratorFactoryFeature()
        : FunctionFeature(
              "flaws_adaptive",
              Argument(
                  "generators",
                  "The linear hierarchy of flaw generators.",
                  "[flaws_astar(), flaws_ilao()]"))
    {
    }
};
} // namespace

namespace probfd::cli::cartesian_abstractions {

void add_adaptive_flaw_generator_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<AdaptiveFlawGeneratorFactoryFeature>(
        "probfd",
        "cartesian_abstractions");
}

} // namespace probfd::cli::cartesian_abstractions