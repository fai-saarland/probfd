#include "probfd_cli/pdbs/trivial_finder_factory.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd/pdbs/trivial_finder_factory.h"

using namespace downward;

using namespace language;

using namespace probfd::pdbs;

using namespace language::bindings;
using namespace language::plugins;

namespace {
class TrivialFinderFactoryFeature
    : public SharedFunctionFeature<
          SubCollectionFinderFactory,
          make_shared_from_arg_tuples<TrivialFinderFactory>> {
public:
    TrivialFinderFactoryFeature()
        : FunctionFeature("finder_trivial_factory")
    {
    }
};
} // namespace

namespace probfd::cli::pdbs {

void add_trivial_finder_factory_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<TrivialFinderFactoryFeature>(
        "probfd",
        "pdbs");
}

} // namespace probfd::cli::pdbs
