
#ifndef PROBFD_CLI_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_STRATEGY_FACTORY_OPTIONS_H
#define PROBFD_CLI_MERGE_AND_SHRINK_MERGE_STRATEGIES_MERGE_STRATEGY_FACTORY_OPTIONS_H

#include "language/bindings/argument.h"

#include "downward/utils/verbosity.h"

#include <tuple>

namespace probfd::cli::merge_and_shrink::merge_strategies {

using MergeStrategyArgs = std::tuple<downward::utils::Verbosity>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<MergeStrategyArgs>>
get_merge_strategy_arguments();

} // namespace probfd::cli::merge_and_shrink::merge_strategies

#endif
