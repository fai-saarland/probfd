#ifndef PROBFD_CLI_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_STRATEGY_FACTORY_SCCS_OPTIONS_H
#define PROBFD_CLI_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_STRATEGY_FACTORY_SCCS_OPTIONS_H

#include "language/bindings/argument.h"

#include "downward/utils/logging.h"

#include <tuple>

namespace probfd::merge_and_shrink::merge_strategies {
enum class OrderOfSCCs;
}

namespace probfd::cli::merge_and_shrink::merge_strategies {

using MergeStrategySCCsArgs =
    std::tuple<probfd::merge_and_shrink::merge_strategies::OrderOfSCCs>;

extern language::bindings::ArgumentGroup<
    std::tuple_size_v<MergeStrategySCCsArgs>>
get_merge_strategy_sccs_arguments();

} // namespace probfd::cli::merge_and_shrink::merge_strategies

#endif