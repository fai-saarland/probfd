#include "probfd_cli/pdbs/cegar/cegar_options.h"

#include "language/bindings/argument.h"

using namespace language;
using namespace language::bindings;

namespace probfd::cli::pdbs {

Argument get_cegar_wildcard_argument()
{
    return Argument(
        "use_wildcard_policies",
        "if true, compute wildcard plans which are sequences of sets of "
        "operators that induce the same transition; otherwise compute regular "
        "plans which are sequences of single operators",
        "false");
}

} // namespace probfd::cli::pdbs
