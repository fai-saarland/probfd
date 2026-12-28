#include "probfd_cli/policy_pickers/subcategory.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/bindings/type_information.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/utils/rng_options.h"

#include "probfd_cli/naming_conventions.h"

#include "probfd/policy_pickers/arbitrary_tiebreaker.h"
#include "probfd/policy_pickers/operator_id_tiebreaker.h"
#include "probfd/policy_pickers/random_tiebreaker.h"
#include "probfd/policy_pickers/vdiff_tiebreaker.h"

#include "probfd/algorithms/fdr_types.h"
#include "probfd/algorithms/policy_picker.h"

#include "probfd/bisimulation/types.h"

#include "probfd/quotients/quotient_system.h"

#include "downward/operator_id.h"
#include "downward/state.h"

#include "downward/utils/rng_options.h"

using namespace downward;
using namespace utils;

using namespace probfd;
using namespace probfd::policy_pickers;

using namespace probfd::cli;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::utils::get_rng_arguments;
using downward::cli::utils::RNGArgs;

namespace {
template <
    template <typename, typename> typename S,
    bool Bisimulation,
    bool Fret>
using Wrapper = std::conditional_t<
    Bisimulation,
    std::conditional_t<
        Fret,
        S<quotients::QuotientState<bisimulation::QuotientState, OperatorID>,
          quotients::QuotientAction<OperatorID>>,
        S<bisimulation::QuotientState, OperatorID>>,
    std::conditional_t<
        Fret,
        S<quotients::QuotientState<State, OperatorID>,
          quotients::QuotientAction<OperatorID>>,
        S<State, OperatorID>>>;

template <bool Bisimulation, bool Fret>
using PolicyPicker = Wrapper<algorithms::PolicyPicker, Bisimulation, Fret>;

template <bool Bisimulation, bool Fret>
class PolicyPickerTypeInformation
    : public TypedTypeInformation<PolicyPicker<Bisimulation, Fret>> {
public:
    PolicyPickerTypeInformation()
        : PolicyPickerTypeInformation::TypedTypeInformation(
              add_mdp_type_to_category<Bisimulation, Fret>("PolicyPicker"))
    {
        this->document_synopsis("Tiebreaker for greedy actions.");
    }
};

template <bool Bisimulation, bool Fret>
class ArbitraryTieBreakerFeature
    : public SharedFunctionFeature<
          PolicyPicker<Bisimulation, Fret>,
          construct_shared<
              Wrapper<ArbitraryTiebreaker, Bisimulation, Fret>,
              bool>> {
    using R = Wrapper<ArbitraryTiebreaker, Bisimulation, Fret>;

public:
    ArbitraryTieBreakerFeature()
        : ArbitraryTieBreakerFeature::FunctionFeature(
              add_mdp_type_to_option<Bisimulation, Fret>(
                  "arbitrary_policy_tiebreaker"),
              Argument("stable_policy", "", "true"))
    {
    }
};

class OperatorIDTieBreakerFeature
    : public SharedFunctionFeature<
          FDRPolicyPicker,
          construct_shared<OperatorIdTiebreaker, bool, bool>> {
public:
    OperatorIDTieBreakerFeature()
        : FunctionFeature(
              "operator_id_policy_tiebreaker",
              Argument("stable_policy", "", "true"),
              Argument("prefer_smaller", "", "true"))
    {
    }
};

template <bool Bisimulation, bool Fret>
class RandomTieBreakerFeature
    : public SharedFunctionFeature<
          PolicyPicker<Bisimulation, Fret>,
          construct_shared<
              Wrapper<RandomTiebreaker, Bisimulation, Fret>,
              bool,
              std::shared_ptr<downward::utils::RandomNumberGenerator>>> {

    using R = Wrapper<RandomTiebreaker, Bisimulation, Fret>;

public:
    RandomTieBreakerFeature()
        : RandomTieBreakerFeature::FunctionFeature(
              add_mdp_type_to_option<Bisimulation, Fret>(
                  "random_policy_tiebreaker"),
              Argument("stable_policy", "", "true"),
              get_rng_arguments())
    {
    }
};

template <bool Bisimulation, bool Fret>
class ValueGapTieBreakerFeature
    : public SharedFunctionFeature<
          PolicyPicker<Bisimulation, Fret>,
          construct_shared<
              Wrapper<VDiffTiebreaker, Bisimulation, Fret>,
              bool,
              bool>> {
    using R = Wrapper<VDiffTiebreaker, Bisimulation, Fret>;

public:
    ValueGapTieBreakerFeature()
        : ValueGapTieBreakerFeature::FunctionFeature(
              add_mdp_type_to_option<Bisimulation, Fret>(
                  "value_gap_policy_tiebreaker"),
              Argument("stable_policy", "", "true"),
              Argument("prefer_large_gaps", "", "true"))
    {
    }
};
} // namespace

namespace probfd::cli::policy_pickers {

void add_policy_picker_features(RawRegistry& raw_registry)
{
    raw_registry
        .insert_type_information_variants<PolicyPickerTypeInformation>();

    raw_registry.insert_feature_plugin<OperatorIDTieBreakerFeature>(
        "probfd",
        "policy_pickers");
    raw_registry.insert_feature_plugins<ArbitraryTieBreakerFeature>(
        "probfd",
        "policy_pickers");
    raw_registry.insert_feature_plugins<RandomTieBreakerFeature>(
        "probfd",
        "policy_pickers");
    raw_registry.insert_feature_plugins<ValueGapTieBreakerFeature>(
        "probfd",
        "policy_pickers");
}

} // namespace probfd::cli::policy_pickers
