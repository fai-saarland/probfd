#ifndef PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SCORING_FUNCTION_FACTORY_MIASM_H
#define PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_SCORING_FUNCTION_FACTORY_MIASM_H

#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory.h"

#include <memory>
#include <optional>
#include <vector>

namespace downward::utils {
class LogProxy;
}

namespace probfd::merge_and_shrink::shrink_strategies {
class ShrinkStrategy;
}

namespace probfd::merge_and_shrink::merge_strategies {

class MergeScoringFunctionFactoryMIASM : public MergeScoringFunctionFactory {
    const bool use_caching;
    const std::shared_ptr<shrink_strategies::ShrinkStrategy> shrink_strategy;
    int max_states;
    int max_states_before_merge;
    int shrink_threshold_before_merge;

public:
    /*
      Handles the defaults of the size limits (see
      handle_shrink_limit_options_defaults) and validates them. Warnings about
      corrected limits are written to the given log.
    */
    MergeScoringFunctionFactoryMIASM(
        std::shared_ptr<shrink_strategies::ShrinkStrategy> shrink_strategy,
        int max_states,
        int max_states_before_merge,
        int shrink_threshold_before_merge,
        bool use_caching,
        downward::utils::LogProxy log);

    /*
      Like the constructor above, but discards the warnings.
    */
    MergeScoringFunctionFactoryMIASM(
        std::shared_ptr<shrink_strategies::ShrinkStrategy> shrink_strategy,
        int max_states,
        int max_states_before_merge,
        int shrink_threshold_before_merge,
        bool use_caching);

    std::unique_ptr<MergeScoringFunction>
    compute_scoring_function(const FactoredTransitionSystem& fts) override;

private:
    std::string name() const override;

    void dump_function_specific_options(
        downward::utils::LogProxy& log) const override;
};

} // namespace probfd::merge_and_shrink::merge_strategies

#endif
