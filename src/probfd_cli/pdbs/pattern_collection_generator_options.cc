#include "probfd_cli/pdbs/pattern_collection_generator_options.h"

#include "language/plugins/plugin.h"

#include "downward_cli/utils/logging_options.h"

using namespace language;
using namespace language::plugins;

using downward::cli::utils::add_log_options_to_feature;

namespace probfd::cli::pdbs {

void add_pattern_collection_generator_options_to_feature(Feature& feature)
{
    add_log_options_to_feature(feature);
}

} // namespace probfd::cli::pdbs
