#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory_miasm.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function_miasm.h"

#include "probfd/merge_and_shrink/distances.h"
#include "probfd/merge_and_shrink/factored_transition_system.h"
#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function_miasm_utils.h"
#include "probfd/merge_and_shrink/shrink_strategies/shrink_strategy.h"
#include "probfd/merge_and_shrink/transition_system.h"
#include "probfd/merge_and_shrink/utils.h"

#include "downward/utils/log_proxy.h"
#include "downward/utils/validation.h"
#include "downward/utils/verbosity.h"

using namespace std;
using namespace downward;

namespace probfd::merge_and_shrink::merge_strategies {

MergeScoringFunctionFactoryMIASM::MergeScoringFunctionFactoryMIASM(
    std::shared_ptr<shrink_strategies::ShrinkStrategy> shrink_strategy,
    int max_states,
    int max_states_before_merge,
    int shrink_threshold_before_merge,
    bool use_caching,
    utils::LogProxy log)
    : use_caching(use_caching)
    , shrink_strategy(std::move(shrink_strategy))
    , max_states(max_states)
    , max_states_before_merge(max_states_before_merge)
    , shrink_threshold_before_merge(shrink_threshold_before_merge)
{
    handle_shrink_limit_options_defaults(
        this->max_states,
        this->max_states_before_merge,
        this->shrink_threshold_before_merge,
        log);

    utils::validate_param_gt(
        "max_states_before_merge",
        this->max_states_before_merge,
        0);

    if (this->max_states < this->max_states_before_merge) {
        throw std::invalid_argument(
            "Argument 'max_states' must be >= argument "
            "'max_states_before_merge'");
    }

    if (this->shrink_threshold_before_merge > this->max_states_before_merge) {
        throw std::invalid_argument(
            "Argument 'shrink_threshold_before_merge' must be <= argument "
            "'max_states_before_merge'");
    }
}

MergeScoringFunctionFactoryMIASM::MergeScoringFunctionFactoryMIASM(
    std::shared_ptr<shrink_strategies::ShrinkStrategy> shrink_strategy,
    int max_states,
    int max_states_before_merge,
    int shrink_threshold_before_merge,
    bool use_caching)
    : MergeScoringFunctionFactoryMIASM(
          std::move(shrink_strategy),
          max_states,
          max_states_before_merge,
          shrink_threshold_before_merge,
          use_caching,
          utils::get_silent_log())
{
}

std::unique_ptr<MergeScoringFunction>
MergeScoringFunctionFactoryMIASM::compute_scoring_function(
    const FactoredTransitionSystem& fts)
{
    return std::make_unique<MergeScoringFunctionMIASM>(
        fts,
        use_caching,
        shrink_strategy,
        max_states,
        max_states_before_merge,
        shrink_threshold_before_merge);
}

void MergeScoringFunctionFactoryMIASM::dump_function_specific_options(
    utils::LogProxy& log) const
{
    if (log.is_at_least_normal()) {
        log.println("Use caching: {}", use_caching ? "yes" : "no");
    }
}

string MergeScoringFunctionFactoryMIASM::name() const
{
    return "miasm";
}

} // namespace probfd::merge_and_shrink