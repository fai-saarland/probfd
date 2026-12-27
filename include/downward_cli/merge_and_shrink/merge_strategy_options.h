#ifndef DOWNWARD_PLUGINS_MERGE_AND_SHRINK_MERGE_STRATEGY_FACTORY_H
#define DOWNWARD_PLUGINS_MERGE_AND_SHRINK_MERGE_STRATEGY_FACTORY_H

#include "language/bindings/argument.h"

#include <tuple>

namespace downward::utils {
enum class Verbosity;
}

namespace downward::cli::merge_and_shrink {

using MergeStrategyArgs = std::tuple<utils::Verbosity>;

extern language::bindings::ArgumentGroup<std::tuple_size_v<MergeStrategyArgs>>
get_merge_strategy_arguments();

} // namespace downward::cli::merge_and_shrink

#endif
