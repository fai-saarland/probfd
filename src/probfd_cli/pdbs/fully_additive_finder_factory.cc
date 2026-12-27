#include "probfd_cli/pdbs/fully_additive_finder_factory.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd/pdbs/fully_additive_finder_factory.h"

using namespace downward;

using namespace language;

using namespace probfd::pdbs;

using namespace language::bindings;
using namespace language::plugins;

namespace {
class FullyAdditiveFinderFactoryFeature
    : public SharedFunctionFeature<
          SubCollectionFinderFactory,
          make_shared_from_arg_tuples<FullyAdditiveFinderFactory>> {
public:
    FullyAdditiveFinderFactoryFeature()
        : FunctionFeature("fully_additive_factory")
    {
    }
};
} // namespace

namespace probfd::cli::pdbs {

void add_fully_additive_finder_factory_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<FullyAdditiveFinderFactoryFeature>(
        "probfd",
        "pdbs");
}

} // namespace probfd::cli::pdbs
