#include "probfd_cli/heuristics/blind_heuristic.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd/heuristics/blind_heuristic.h"

using namespace downward;
using namespace utils;

using namespace probfd;
using namespace probfd::heuristics;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class BlindHeuristicFactoryFeature
    : public SharedFunctionFeature<
          TaskHeuristicFactory,
          make_shared_from_arg_tuples<BlindHeuristicFactory>> {
public:
    BlindHeuristicFactoryFeature()
        : FunctionFeature("blind_heuristic")
    {
        document_title("Blind Heuristic");
        document_synopsis(
            "This heuristic always returns an estimate of 0 for every state.");
    }
};
} // namespace

namespace probfd::cli::heuristics {

void add_blind_heuristic_factory_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<BlindHeuristicFactoryFeature>(
        "probfd",
        "heuristics");
}

} // namespace probfd::cli::heuristics
