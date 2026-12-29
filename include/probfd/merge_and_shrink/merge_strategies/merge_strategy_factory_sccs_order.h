#ifndef PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_STRATEGY_FACTORY_SCCS_ORDER_H
#define PROBFD_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_STRATEGY_FACTORY_SCCS_ORDER_H

#include "probfd/merge_and_shrink/merge_strategies/merge_strategy_factory.h"

namespace probfd::merge_and_shrink::merge_strategies {
class MergeSelectorFactory;
} // namespace probfd::merge_and_shrink::merge_strategies

namespace probfd::merge_and_shrink::merge_strategies {

enum class OrderOfSCCs {
    TOPOLOGICAL,
    REVERSE_TOPOLOGICAL,
    DECREASING,
    INCREASING
};

class MergeStrategyFactorySCCs : public MergeStrategyFactory {
protected:
    OrderOfSCCs order_of_sccs;

    explicit MergeStrategyFactorySCCs(
        downward::utils::Verbosity verbosity,
        OrderOfSCCs order_of_sccs);
};

} // namespace probfd::merge_and_shrink::merge_strategies

#endif
