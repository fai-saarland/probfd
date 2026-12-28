#include "probfd_cli/successor_samplers/subcategory.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/bindings/type_information.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/utils/rng_options.h"

#include "probfd_cli/naming_conventions.h"

#include "probfd/successor_samplers/arbitrary_sampler.h"
#include "probfd/successor_samplers/most_likely_sampler.h"
#include "probfd/successor_samplers/random_successor_sampler.h"
#include "probfd/successor_samplers/uniform_successor_sampler.h"
#include "probfd/successor_samplers/vbiased_successor_sampler.h"
#include "probfd/successor_samplers/vdiff_successor_sampler.h"

#include "probfd/bisimulation/types.h"

#include "probfd/quotients/quotient_system.h"

#include "downward/operator_id.h"

#include <memory>

using namespace downward;
using namespace downward::utils;

using namespace probfd;
using namespace probfd::cli;

using namespace probfd::successor_samplers;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::utils::get_rng_arguments;
using downward::cli::utils::RNGArgs;

namespace {
template <template <typename> typename S, bool Fret>
using Wrapper = std::conditional_t<
    Fret,
    S<quotients::QuotientAction<OperatorID>>,
    S<OperatorID>>;

template <bool Fret>
using SuccessorSampler = Wrapper<algorithms::SuccessorSampler, Fret>;

template <bool Fret>
class SuccessorSamplerTypeInformation
    : public TypedTypeInformation<SuccessorSampler<Fret>> {
public:
    SuccessorSamplerTypeInformation()
        : TypedTypeInformation<SuccessorSampler<Fret>>(
              add_mdp_type_to_category<false, Fret>("SuccessorSampler"))
    {
    }
};

template <bool Fret>
class ArbitrarySuccessorSamplerFeature
    : public SharedFunctionFeature<
          SuccessorSampler<Fret>,
          construct_shared<Wrapper<ArbitrarySuccessorSampler, Fret>>> {
public:
    ArbitrarySuccessorSamplerFeature()
        : ArbitrarySuccessorSamplerFeature::FunctionFeature(
              add_mdp_type_to_option<false, Fret>(
                  "arbitrary_successor_sampler"))
    {
    }
};

template <bool Fret>
class MostLikelySuccessorSamplerFeature
    : public SharedFunctionFeature<
          SuccessorSampler<Fret>,
          construct_shared<Wrapper<MostLikelySuccessorSampler, Fret>>> {
public:
    MostLikelySuccessorSamplerFeature()
        : MostLikelySuccessorSamplerFeature::FunctionFeature(
              add_mdp_type_to_option<false, Fret>(
                  "most_likely_successor_Sampler"))
    {
    }
};

template <bool Fret>
class UniformSuccessorSamplerFeature
    : public SharedFunctionFeature<
          SuccessorSampler<Fret>,
          construct_shared<
              Wrapper<UniformSuccessorSampler, Fret>,
              std::shared_ptr<downward::utils::RandomNumberGenerator>>> {
public:
    UniformSuccessorSamplerFeature()
        : UniformSuccessorSamplerFeature::FunctionFeature(
              add_mdp_type_to_option<false, Fret>(
                  "uniform_random_successor_sampler"),
              get_rng_arguments())
    {
    }
};

template <bool Fret>
class RandomSuccessorSamplerFeature
    : public SharedFunctionFeature<
          SuccessorSampler<Fret>,
          construct_shared<
              Wrapper<RandomSuccessorSampler, Fret>,
              std::shared_ptr<downward::utils::RandomNumberGenerator>>> {
public:
    RandomSuccessorSamplerFeature()
        : RandomSuccessorSamplerFeature::FunctionFeature(
              add_mdp_type_to_option<false, Fret>("random_successor_sampler"),
              get_rng_arguments())
    {
    }
};

template <bool Fret>
class VBiasedSuccessorSamplerFeature
    : public SharedFunctionFeature<
          SuccessorSampler<Fret>,
          construct_shared<
              Wrapper<VBiasedSuccessorSampler, Fret>,
              std::shared_ptr<downward::utils::RandomNumberGenerator>>> {
public:
    VBiasedSuccessorSamplerFeature()
        : VBiasedSuccessorSamplerFeature::FunctionFeature(
              add_mdp_type_to_option<false, Fret>("vbiased_successor_sampler"),
              get_rng_arguments())
    {
    }
};

template <bool Fret>
class VDiffSuccessorSamplerFeature
    : public SharedFunctionFeature<
          SuccessorSampler<Fret>,
          construct_shared<
              Wrapper<VDiffSuccessorSampler, Fret>,
              std::shared_ptr<downward::utils::RandomNumberGenerator>,
              bool>> {
public:
    VDiffSuccessorSamplerFeature()
        : VDiffSuccessorSamplerFeature::FunctionFeature(
              add_mdp_type_to_option<false, Fret>(
                  "value_gap_successor_sampler"),
              get_rng_arguments(),
              Argument("prefer_large_gaps", "", "true"))
    {
    }
};
} // namespace

namespace probfd::cli::successor_samplers {

void add_successor_sampler_features(RawRegistry& raw_registry)
{
    raw_registry
        .insert_type_information_variants<SuccessorSamplerTypeInformation>();
    raw_registry.insert_feature_plugins<ArbitrarySuccessorSamplerFeature>(
        "probfd",
        "successor_samplers");
    raw_registry.insert_feature_plugins<MostLikelySuccessorSamplerFeature>(
        "probfd",
        "successor_samplers");
    raw_registry.insert_feature_plugins<RandomSuccessorSamplerFeature>(
        "probfd",
        "successor_samplers");
    raw_registry.insert_feature_plugins<UniformSuccessorSamplerFeature>(
        "probfd",
        "successor_samplers");
    raw_registry.insert_feature_plugins<VBiasedSuccessorSamplerFeature>(
        "probfd",
        "successor_samplers");
    raw_registry.insert_feature_plugins<VDiffSuccessorSamplerFeature>(
        "probfd",
        "successor_samplers");
}

} // namespace probfd::cli::successor_samplers
