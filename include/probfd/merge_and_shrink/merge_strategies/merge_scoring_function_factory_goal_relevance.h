#ifndef PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SCORING_FUNCTION_FACTORY_GOAL_RELEVANCE_H
#define PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SCORING_FUNCTION_FACTORY_GOAL_RELEVANCE_H

#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory.h"

namespace probfd::merge_and_shrink::merge_strategies {

class MergeScoringFunctionFactoryGoalRelevance
    : public MergeScoringFunctionFactory {
public:
    std::unique_ptr<MergeScoringFunction>
    compute_scoring_function(const FactoredTransitionSystem& fts) override;

private:
    std::string name() const override;
};

} // namespace probfd::merge_and_shrink::merge_strategies

#endif // PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SCORING_FUNCTION_FACTORY_GOAL_RELEVANCE_H
