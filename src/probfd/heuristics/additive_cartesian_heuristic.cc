#include "probfd/heuristics/additive_cartesian_heuristic.h"

#include "probfd/heuristics/utils.h"

#include "probfd/cartesian_abstractions/cartesian_heuristic_function.h"
#include "probfd/cartesian_abstractions/cost_saturation.h"
#include "probfd/cartesian_abstractions/types.h"
#include "probfd/cartesian_abstractions/utils.h"

#include "probfd/task_heuristic_factory.h"

#include "downward/utils/log_proxy.h"
#include "downward/utils/validation.h"
#include "downward/utils/verbosity.h"

#include <cassert>
#include <ostream>
#include <utility>

using namespace std;
using namespace downward;
using namespace probfd::cartesian_abstractions;

namespace probfd::heuristics {

AdditiveCartesianHeuristic::AdditiveCartesianHeuristic(
    std::vector<CartesianHeuristicFunction> heuristic_functions)
    : heuristic_functions_(std::move(heuristic_functions))
{
}

AdditiveCartesianHeuristic::AdditiveCartesianHeuristic(
    AdditiveCartesianHeuristic&&) noexcept = default;

AdditiveCartesianHeuristic::~AdditiveCartesianHeuristic() = default;

value_t AdditiveCartesianHeuristic::evaluate(const State& state) const
{
    const auto get_estimate = std::bind_back(
        &CartesianHeuristicFunction::get_value,
        std::cref(state));

    return sum_estimate(
        heuristic_functions_ | std::views::transform(get_estimate));
}

AdditiveCartesianHeuristicFactory::AdditiveCartesianHeuristicFactory(
    std::vector<shared_ptr<SubtaskGenerator>> subtasks,
    shared_ptr<FlawGeneratorFactory> flaw_generator_factory,
    shared_ptr<SplitSelectorFactory> split_selector_factory,
    int max_states,
    int max_transitions,
    utils::FSeconds max_time,
    bool use_general_costs,
    utils::Verbosity verbosity)
    : subtask_generators(std::move(subtasks))
    , flaw_generator_factory(std::move(flaw_generator_factory))
    , split_selector_factory(std::move(split_selector_factory))
    , max_states(max_states)
    , max_transitions(max_transitions)
    , max_time(max_time)
    , use_general_costs(use_general_costs)
    , log_(get_log_for_verbosity(verbosity))
{
    utils::validate_param_geq("max_states", max_states, 1);
    utils::validate_param_non_negative("max_transitions", max_transitions);
    utils::validate_param_non_negative("max_time", max_time.count());
}

std::unique_ptr<FDRHeuristic> AdditiveCartesianHeuristicFactory::create_object(
    const SharedProbabilisticTask& task)
{
    if (log_.is_at_least_normal()) {
        log_.println("Initializing additive Cartesian heuristic...");
    }

    return std::make_unique<AdditiveCartesianHeuristic>(
        generate_heuristic_functions(
            subtask_generators,
            *flaw_generator_factory,
            *split_selector_factory,
            max_states,
            max_transitions,
            max_time,
            use_general_costs,
            log_,
            task));
}

} // namespace probfd::heuristics
