#include "probfd_cli/pdbs/max_orthogonal_finder_factory.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd/pdbs/max_orthogonal_finder_factory.h"

using namespace downward;

using namespace language;

using namespace probfd::pdbs;

using namespace language::bindings;
using namespace language::plugins;

namespace {
class AdditiveMaxOrthogonalityFinderFactoryFeature
    : public SharedFunctionFeature<
          SubCollectionFinderFactory,
          make_shared_from_arg_tuples<AdditiveMaxOrthogonalityFinderFactory>> {
public:
    AdditiveMaxOrthogonalityFinderFactoryFeature()
        : FunctionFeature("additive_max_orthogonality_factory")
    {
    }
};

class MultiplicativeMaxOrthogonalityFinderFactoryFeature
    : public SharedFunctionFeature<
          SubCollectionFinderFactory,
          make_shared_from_arg_tuples<
              MultiplicativeMaxOrthogonalityFinderFactory>> {
public:
    MultiplicativeMaxOrthogonalityFinderFactoryFeature()
        : FunctionFeature("multiplicative_max_orthogonality_factory")
    {
    }
};
} // namespace

namespace probfd::cli::pdbs {

void add_max_orthogonal_finder_factory_feature(RawRegistry& raw_registry)
{
    raw_registry
        .insert_feature_plugin<AdditiveMaxOrthogonalityFinderFactoryFeature>(
            "probfd",
            "pdbs");
    raw_registry.insert_feature_plugin<
        MultiplicativeMaxOrthogonalityFinderFactoryFeature>("probfd", "pdbs");
}

} // namespace probfd::cli::pdbs
