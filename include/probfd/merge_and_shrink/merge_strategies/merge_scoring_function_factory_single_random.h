#ifndef PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SCORING_FUNCTION_FACTORY_SINGLE_RANDOM_H
#define PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SCORING_FUNCTION_FACTORY_SINGLE_RANDOM_H

#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory.h"

#include <memory>

namespace downward::utils {
class RandomNumberGenerator;
}

namespace probfd::merge_and_shrink::merge_strategies {

class MergeScoringFunctionFactorySingleRandom
    : public MergeScoringFunctionFactory {
    std::shared_ptr<downward::utils::RandomNumberGenerator> rng;

public:
    explicit MergeScoringFunctionFactorySingleRandom(
        std::shared_ptr<downward::utils::RandomNumberGenerator> rng);

    std::unique_ptr<MergeScoringFunction>
    compute_scoring_function(const FactoredTransitionSystem& fts) override;

private:
    std::string name() const override;

    void dump_function_specific_options(
        downward::utils::LogProxy& log) const override;
};

} // namespace probfd::merge_and_shrink::merge_strategies

#endif
