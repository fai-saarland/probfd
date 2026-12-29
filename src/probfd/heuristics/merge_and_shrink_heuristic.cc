#include "probfd/heuristics/merge_and_shrink_heuristic.h"

#include "probfd/merge_and_shrink/distances.h"
#include "probfd/merge_and_shrink/factored_mapping.h"
#include "probfd/merge_and_shrink/factored_transition_system.h"
#include "probfd/merge_and_shrink/transition_system.h"

#include "probfd/task_heuristic_factory.h"

#include "probfd/heuristics/utils.h"

using namespace std;
using namespace downward;
using namespace probfd::merge_and_shrink;

namespace probfd::heuristics {

FactorDistances::FactorDistances(
    std::unique_ptr<FactoredMapping> factored_mapping,
    Distances& distances)
    : factored_mapping(std::move(factored_mapping))
    , distance_table(distances.extract_goal_distances())
{
}

FactorDistances::FactorDistances(
    std::unique_ptr<FactoredMapping> factored_mapping,
    const Labels& labels,
    const TerminationCostPair& termination_costs,
    const TransitionSystem& ts)
    : factored_mapping(std::move(factored_mapping))
    , distance_table(ts.get_size(), DISTANCE_UNKNOWN)
{
    compute_goal_distances(labels, termination_costs, ts, distance_table);
}

FactorDistances::~FactorDistances() = default;
FactorDistances::FactorDistances(FactorDistances&&) noexcept = default;
FactorDistances&
FactorDistances::operator=(FactorDistances&&) noexcept = default;

value_t FactorDistances::lookup_distance(const State& state) const
{
    const int abs = factored_mapping->get_abstract_state(state);
    return abs == PRUNED_STATE ? INFINITE_VALUE : distance_table[abs];
}

MergeAndShrinkHeuristic::MergeAndShrinkHeuristic(
    std::vector<FactorDistances> factor_distances)
    : factor_distances_(std::move(factor_distances))
{
}

MergeAndShrinkHeuristic::~MergeAndShrinkHeuristic() = default;

value_t MergeAndShrinkHeuristic::evaluate(const State& state) const
{
    const auto get_estimate =
        std::bind_back(&FactorDistances::lookup_distance, std::cref(state));

    return max_estimate(
        factor_distances_ | std::views::transform(get_estimate));
}

} // namespace probfd::heuristics