#include "probfd_cli/cartesian_abstractions/trace_based_flaw_generator.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd/cartesian_abstractions/trace_based_flaw_generator.h"

using namespace downward;
using namespace utils;

using namespace probfd::cartesian_abstractions;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class AStarFlawGeneratorFactoryFeature
    : public SharedFunctionFeature<
          FlawGeneratorFactory,
          make_shared_from_arg_tuples<AStarFlawGeneratorFactory>> {
public:
    AStarFlawGeneratorFactoryFeature()
        : FunctionFeature("flaws_astar")
    {
    }
};
} // namespace

namespace probfd::cli::cartesian_abstractions {

void add_astar_flaw_generator_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<AStarFlawGeneratorFactoryFeature>(
        "probfd",
        "cartesian_abstractions");
}

} // namespace probfd::cli::cartesian_abstractions
