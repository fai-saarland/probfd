
#ifndef PROBFD_CLI_MERGE_AND_SHRINK_MERGE_STRATEGY_FACTORY_OPTIONS_H
#define PROBFD_CLI_MERGE_AND_SHRINK_MERGE_STRATEGY_FACTORY_OPTIONS_H

#include "downward/utils/logging.h"

#include <tuple>

namespace language::plugins {
class Feature;
class Options;
} // namespace language::plugins

namespace probfd::cli::merge_and_shrink {

extern void
add_merge_strategy_options_to_feature(language::plugins::Feature& feature);

using MergeStrategyArgs = std::tuple<downward::utils::Verbosity>;

extern MergeStrategyArgs
get_merge_strategy_args_from_options(const language::plugins::Options& options);

} // namespace probfd::cli::merge_and_shrink

#endif
