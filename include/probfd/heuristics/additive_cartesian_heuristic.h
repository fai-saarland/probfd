#ifndef PROBFD_HEURISTICS_ADDITIVE_CARTESIAN_HEURISTIC_H
#define PROBFD_HEURISTICS_ADDITIVE_CARTESIAN_HEURISTIC_H

#include "probfd/fdr_types.h"
#include "probfd/heuristic.h"
#include "probfd/task_heuristic_factory.h"

#include "downward/utils/durations.h"
#include "downward/utils/log_proxy.h"
#include "downward/utils/verbosity.h"

#include <memory>
#include <vector>

// Forward Declarations
namespace probfd::cartesian_abstractions {
class CartesianHeuristicFunction;
class FlawGeneratorFactory;
class SplitSelectorFactory;
class SubtaskGenerator;
} // namespace probfd::cartesian_abstractions

namespace probfd::heuristics {

/*
  Store CartesianHeuristicFunctions and compute overall heuristic by
  summing all of their values.
*/
class AdditiveCartesianHeuristic final : public FDRHeuristic {
    std::vector<cartesian_abstractions::CartesianHeuristicFunction>
        heuristic_functions_;

public:
    explicit AdditiveCartesianHeuristic(
        std::vector<cartesian_abstractions::CartesianHeuristicFunction>
            heuristic_functions);

    AdditiveCartesianHeuristic(AdditiveCartesianHeuristic&&) noexcept;

    ~AdditiveCartesianHeuristic() override;

    value_t evaluate(const downward::State& state) const override;
};

class AdditiveCartesianHeuristicFactory final : public TaskHeuristicFactory {
    const std::vector<std::shared_ptr<cartesian_abstractions::SubtaskGenerator>>
        subtask_generators;
    const std::shared_ptr<cartesian_abstractions::FlawGeneratorFactory>
        flaw_generator_factory;
    const std::shared_ptr<cartesian_abstractions::SplitSelectorFactory>
        split_selector_factory;
    const int max_states;
    const int max_transitions;
    const downward::utils::FSeconds max_time;
    const bool use_general_costs;

    mutable downward::utils::LogProxy log_;

public:
    AdditiveCartesianHeuristicFactory(
        std::vector<std::shared_ptr<cartesian_abstractions::SubtaskGenerator>>
            subtasks,
        std::shared_ptr<cartesian_abstractions::FlawGeneratorFactory>
            flaw_generator_factory,
        std::shared_ptr<cartesian_abstractions::SplitSelectorFactory>
            split_selector_factory,
        int max_states,
        int max_transitions,
        downward::utils::FSeconds max_time,
        bool use_general_costs,
        downward::utils::Verbosity verbosity);

    std::unique_ptr<FDRHeuristic> create_object(
        const SharedProbabilisticTask& task) override;
};

} // namespace probfd::heuristics

#endif // PROBFD_HEURISTICS_ADDITIVE_CARTESIAN_HEURISTIC_H
