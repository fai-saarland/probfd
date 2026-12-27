#include "downward_cli/merge_and_shrink/merge_strategy_options.h"

#include "downward_cli/utils/logging_options.h"

#include "language/bindings/argument.h"

using namespace std;

using namespace language;
using namespace language::bindings;

using namespace downward::cli::utils;

namespace downward::cli::merge_and_shrink {

ArgumentGroup<std::tuple_size_v<MergeStrategyArgs>>
get_merge_strategy_arguments()
{
    return join_arguments(get_log_arguments());
}

} // namespace downward::cli::merge_and_shrink
