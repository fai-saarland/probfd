#include "probfd_cli/pdbs/cegar/sampling_flaw_finder.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/utils/rng_options.h"

#include "probfd/pdbs/cegar/sampling_flaw_finder.h"

#include "downward/utils/rng_options.h"

using namespace downward;
using namespace utils;

using namespace probfd::pdbs::cegar;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::utils::get_rng_arguments;
using downward::cli::utils::RNGArgs;

namespace {
class SamplingFlawFinderFeature
    : public SharedFunctionFeature<
          FlawFindingStrategy,
          construct_shared<
              SamplingFlawFinder,
              std::shared_ptr<downward::utils::RandomNumberGenerator>,
              int>> {
public:
    SamplingFlawFinderFeature()
        : FunctionFeature(
              "sampling_flaw_finder",
              get_rng_arguments(),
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

void add_sampling_flaw_finder_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<SamplingFlawFinderFeature>(
        "probfd",
        "pdbs",
        "cegar");
}

} // namespace probfd::cli::pdbs::cegar
