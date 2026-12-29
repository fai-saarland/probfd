#ifndef MERGE_AND_SHRINK_MERGE_STRATEGY_FACTORY_H
#define MERGE_AND_SHRINK_MERGE_STRATEGY_FACTORY_H

#include "downward/abstract_task.h"

#include "downward/utils/log_proxy.h"
#include "downward/utils/verbosity.h"

#include <memory>
#include <string>

namespace downward::merge_and_shrink {
class FactoredTransitionSystem;
class MergeStrategy;

class MergeStrategyFactory {
protected:
    mutable utils::LogProxy log;

    virtual std::string name() const = 0;
    virtual void dump_strategy_specific_options() const = 0;

public:
    explicit MergeStrategyFactory(utils::Verbosity verbosity);

    virtual ~MergeStrategyFactory() = default;

    void dump_options() const;
    virtual std::unique_ptr<MergeStrategy> compute_merge_strategy(
        const AbstractTaskTuple& task,
        const FactoredTransitionSystem& fts) = 0;
    virtual bool requires_init_distances() const = 0;
    virtual bool requires_goal_distances() const = 0;
};

} // namespace merge_and_shrink

#endif
