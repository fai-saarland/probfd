#include "downward_cli/utils/rng_options.h"

#include "downward/utils/rng.h"
#include "downward/utils/rng_options.h"

#include "language/plugins/plugin.h"

using namespace std;

using namespace language;

namespace downward::cli::utils {

namespace {

class SeededRNGFeature
    : public plugins::SharedFunctionFeature<
          downward::utils::RandomNumberGenerator,
          plugins::make_shared_from_arg_tuples<
              downward::utils::RandomNumberGenerator,
              int>> {
public:
    SeededRNGFeature()
        : FunctionFeature(
              "seeded_rng",
              plugins::Argument(
                  "random_seed",
                  "the random seed with which the rng is initialized"))
    {
    }
};

class DefaultRNGFeature
    : public plugins::SharedFunctionFeature<
          downward::utils::RandomNumberGenerator,
          downward::utils::get_default_rng> {
public:
    DefaultRNGFeature()
        : FunctionFeature("default_rng")
    {
    }
};

} // namespace

plugins::ArgumentGroup<std::tuple_size_v<RNGArgs>> get_rng_arguments()
{
    return plugins::join_arguments(
        plugins::Argument(
            "rng",
            "A random number generator.",
            "downward::utils::default_rng()"));
}

void add_rng_category(language::plugins::RawRegistry& raw_registry)
{
    auto& category =
        raw_registry
            .insert_type_information<downward::utils::RandomNumberGenerator>(
                "RandomNumberGenerator");
    category.document_synopsis("Represents a random number generator.");
}

void add_rng_features(language::plugins::RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<DefaultRNGFeature>("downward", "utils");
    raw_registry.insert_feature_plugin<SeededRNGFeature>("downward", "utils");
}

} // namespace downward::cli::utils
