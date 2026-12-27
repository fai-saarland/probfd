#include "probfd_cli/pdbs/cegar/pucs_flaw_finder.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd/pdbs/cegar/pucs_flaw_finder.h"

using namespace downward;
using namespace utils;

using namespace probfd::pdbs::cegar;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class PUCSFlawFinderFeature
    : public SharedFunctionFeature<
          FlawFindingStrategy,
          make_shared_from_arg_tuples<PUCSFlawFinder, int>> {
public:
    PUCSFlawFinderFeature()
        : FunctionFeature(
              "pucs_flaw_finder",
              Argument(
                  "max_search_states",
                  "Maximal number of generated states after which the flaw "
                  "search is "
                  "aborted.",
                  "20'000'000"))
    {
    }
};
} // namespace

namespace probfd::cli::pdbs::cegar {

void add_pucs_flaw_finder_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<PUCSFlawFinderFeature>(
        "probfd",
        "pdbs",
        "cegar");
}

} // namespace probfd::cli::pdbs::cegar
