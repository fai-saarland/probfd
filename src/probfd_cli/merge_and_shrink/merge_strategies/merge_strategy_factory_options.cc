#include "probfd_cli/merge_and_shrink/merge_strategies/merge_strategy_factory_options.h"

#include "language/bindings/argument.h"

#include "downward_cli/utils/logging_options.h"

using namespace std;
using namespace downward;

using namespace language;
using namespace language::bindings;

namespace probfd::cli::merge_and_shrink::merge_strategies {

ArgumentGroup<std::tuple_size_v<MergeStrategyArgs>>
get_merge_strategy_arguments()
{
    return join_arguments(downward::cli::utils::get_log_arguments());
}

} // namespace probfd::cli::merge_and_shrink
