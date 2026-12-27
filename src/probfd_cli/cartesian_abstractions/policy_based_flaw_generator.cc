#include "probfd_cli/cartesian_abstractions/policy_based_flaw_generator.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd/cartesian_abstractions/policy_based_flaw_generator.h"

using namespace downward;
using namespace utils;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using namespace probfd::cartesian_abstractions;

namespace {
class ILAOFlawGeneratorFactoryFeature
    : public SharedFunctionFeature<
          FlawGeneratorFactory,
          make_shared_from_arg_tuples<
              ILAOFlawGeneratorFactory,
              probfd::value_t,
              int>> {
public:
    ILAOFlawGeneratorFactoryFeature()
        : FunctionFeature(
              "flaws_ilao",
              Argument(
                  "convergence_epsilon",
                  "The tolerance for convergence checks.",
                  "10e-4"),
              Argument(
                  "max_search_states",
                  "maximum number of concrete states allowed to be generated "
                  "during "
                  "flaw search before giving up",
                  "infinity"))
    {
    }
};
} // namespace

namespace probfd::cli::cartesian_abstractions {

void add_policy_based_flaw_generator_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<ILAOFlawGeneratorFactoryFeature>(
        "probfd",
        "cartesian_abstractions");
}

} // namespace probfd::cli::cartesian_abstractions