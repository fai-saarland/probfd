#include "probfd_cli/pdbs/cegar/cegar_options.h"

#include "language/plugins/plugin.h"

using namespace language;
using namespace language::plugins;

namespace probfd::cli::pdbs {

void add_cegar_wildcard_option_to_feature(Feature& feature)
{
    feature.add_option<bool>(
        "use_wildcard_policies",
        "if true, compute wildcard plans which are sequences of sets of "
        "operators that induce the same transition; otherwise compute regular "
        "plans which are sequences of single operators",
        "false");
}

} // namespace probfd::cli::pdbs
