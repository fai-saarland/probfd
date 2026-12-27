#include "probfd_cli/pdbs/cegar/bfs_flaw_finder.h"

#include "language/plugins/raw_registry.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"

#include "probfd/pdbs/cegar/bfs_flaw_finder.h"

using namespace downward;
using namespace probfd::pdbs::cegar;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class BFSFlawFinderFeature
    : public SharedFunctionFeature<
          FlawFindingStrategy,
          make_shared_from_arg_tuples<BFSFlawFinder, int>> {
public:
    BFSFlawFinderFeature()
        : FunctionFeature(
              "bfs_flaw_finder",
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

void add_bfs_flaw_finder_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<BFSFlawFinderFeature>(
        "probfd",
        "pdbs",
        "cegar");
}

} // namespace probfd::cli::pdbs::cegar
