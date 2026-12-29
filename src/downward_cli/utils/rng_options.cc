#include "downward_cli/utils/rng_options.h"

#include "downward/utils/rng.h"
#include "downward/utils/rng_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"

#include "language/plugins/registry.h"

using namespace std;

using namespace language::bindings;
using namespace language;

namespace downward::cli::utils {

namespace {

class SeededRNGFeature
    : public bindings::SharedFunctionFeature<
          downward::utils::RandomNumberGenerator,
          bindings::
              construct_shared<downward::utils::RandomNumberGenerator, int>> {
public:
    SeededRNGFeature()
        : FunctionFeature(
              "seeded_rng",
              bindings::Argument(
                  "random_seed",
                  "the random seed with which the rng is initialized"))
    {
    }
};

class DefaultRNGFeature
    : public bindings::SharedFunctionFeature<
          downward::utils::RandomNumberGenerator,
          downward::utils::get_default_rng> {
public:
    DefaultRNGFeature()
        : FunctionFeature("default_rng")
    {
    }
};

} // namespace

bindings::ArgumentGroup<std::tuple_size_v<RNGArgs>> get_rng_arguments()
{
    return bindings::join_arguments(
        bindings::Argument(
            "rng",
            "A random number generator.",
            "downward::utils::default_rng()"));
}

void add_rng_category(language::plugins::Registry& registry)
{
    auto& category =
        registry
            .insert_type_information<downward::utils::RandomNumberGenerator>(
                "RandomNumberGenerator");
    category.document_synopsis("Represents a random number generator.");
}

void add_rng_features(language::plugins::Registry& registry)
{
    registry.insert_feature_plugin<DefaultRNGFeature>("downward", "utils");
    registry.insert_feature_plugin<SeededRNGFeature>("downward", "utils");
}

} // namespace downward::cli::utils
