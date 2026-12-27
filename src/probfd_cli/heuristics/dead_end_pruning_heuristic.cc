#include "probfd_cli/heuristics/dead_end_pruning_heuristic.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd/heuristics/dead_end_pruning_heuristic.h"

using namespace downward;

using namespace probfd;
using namespace probfd::heuristics;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class DeadEndPruningHeuristicFactoryFeature
    : public SharedFunctionFeature<
          TaskHeuristicFactory,
          make_shared_from_arg_tuples<
              DeadEndPruningHeuristicFactory,
              std::shared_ptr<downward::TaskDependentFactory<Evaluator>>>> {
public:
    DeadEndPruningHeuristicFactoryFeature()
        : FunctionFeature("dead_end_pruning_heuristic", Argument("evaluator"))
    {
        document_title("Dead-End Pruning Heuristic");
        document_synopsis(
            "This heuristic applies a classical planning heuristic h on the "
            "all-outcomes determinization of the planning task. "
            "The estimate for a state s returned by this heuristic is infinity "
            "if h(s) is infinity in the all-outcomes determinization. "
            "Otherwise, the heuristic value is 0.");
    }
};
} // namespace

namespace probfd::cli::heuristics {

void add_dead_end_pruning_heuristic_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<DeadEndPruningHeuristicFactoryFeature>(
        "probfd",
        "heuristics");
}

} // namespace probfd::cli::heuristics
