#ifndef PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_STRATEGY_FACTORY_H
#define PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_STRATEGY_FACTORY_H

#include "downward/utils/logging.h"
#include "probfd/probabilistic_task.h"

#include <string>

namespace probfd::merge_and_shrink {
class FactoredTransitionSystem;
} // namespace probfd::merge_and_shrink

namespace probfd::merge_and_shrink::merge_strategies {
class MergeStrategy;
} // namespace probfd::merge_and_shrink::merge_strategies

namespace probfd::merge_and_shrink::merge_strategies {

class MergeStrategyFactory {
protected:
    mutable downward::utils::LogProxy log;

public:
    explicit MergeStrategyFactory(downward::utils::Verbosity verbosity);

    virtual ~MergeStrategyFactory() = default;

    void dump_options() const;

    virtual std::unique_ptr<MergeStrategy> compute_merge_strategy(
        const SharedProbabilisticTask& task,
        const FactoredTransitionSystem& fts) = 0;

    virtual bool requires_liveness() const = 0;
    virtual bool requires_goal_distances() const = 0;

protected:
    virtual std::string name() const = 0;
    virtual void dump_strategy_specific_options() const = 0;
};

} // namespace probfd::merge_and_shrink::merge_strategies

#endif
