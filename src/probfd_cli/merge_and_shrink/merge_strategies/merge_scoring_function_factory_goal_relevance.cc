#include "probfd_cli/merge_and_shrink/merge_strategies/merge_scoring_function_factory_goal_relevance.h"

#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory_goal_relevance.h"

#include "probfd/merge_and_shrink/transition_system.h"

using namespace std;
using namespace downward;
using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::merge_strategies;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class MergeScoringFunctionGoalRelevanceFeature
    : public SharedFunctionFeature<
          MergeScoringFunctionFactory,
          construct_shared<MergeScoringFunctionFactoryGoalRelevance>> {
public:
    MergeScoringFunctionGoalRelevanceFeature()
        : FunctionFeature("goal_relevance")
    {
        document_title("Goal relevance scoring");
        document_synopsis(
            "This scoring function assigns a merge candidate a value of 0 iff "
            "at "
            "least one of the two transition systems of the merge candidate is "
            "goal relevant in the sense that there is an abstract non-goal "
            "state. "
            "All other candidates get a score of positive infinity.");
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink::merge_strategies {

void add_merge_scoring_function_goal_relevance_feature(Registry& registry)
{
    registry.insert_feature_plugin<MergeScoringFunctionGoalRelevanceFeature>(
        "probfd",
        "merge_and_shrink");
}

} // namespace probfd::cli::merge_and_shrink
