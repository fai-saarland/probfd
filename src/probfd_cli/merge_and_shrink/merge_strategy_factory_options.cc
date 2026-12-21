#include "probfd_cli/merge_and_shrink/merge_strategy_factory_options.h"

#include "language/plugins/plugin.h"

#include "downward_cli/utils/logging_options.h"

using namespace std;
using namespace downward;

using namespace language;
using namespace language::plugins;

namespace probfd::cli::merge_and_shrink {

void add_merge_strategy_options_to_feature(Feature& feature)
{
    downward::cli::utils::add_log_options_to_feature(feature);
}

} // namespace probfd::cli::merge_and_shrink
