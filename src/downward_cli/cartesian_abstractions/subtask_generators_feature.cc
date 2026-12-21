#include "downward_cli/cartesian_abstractions/subtask_generators_features.h"

#include "language/plugins/plugin.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/utils/rng_options.h"

#include "downward/task_dependent_factory.h"

#include "downward/cartesian_abstractions/subtask_generators.h"

#include "downward/heuristics/additive_heuristic.h"

#include "downward/utils/logging.h"

using namespace std;
using namespace downward;
using namespace downward::cartesian_abstractions;
using namespace downward::utils;

using namespace downward::cli;

using namespace language;
using namespace language::plugins;

using downward::cli::utils::add_rng_options_to_feature;
using downward::cli::utils::get_rng_arguments_from_options;

namespace {
void add_fact_order_option(Feature& feature)
{
    feature.add_option<FactOrder>(
        "order",
        "ordering of goal or landmark facts",
        "hadd_down");
    add_rng_options_to_feature(feature);
}

using FactOrderArgs =
    tuple<FactOrder, std::shared_ptr<downward::utils::RandomNumberGenerator>>;

class TaskDuplicatorFeature
    : public SharedFunctionFeature<
          SubtaskGenerator,
          make_shared_from_arg_tuples<TaskDuplicator, int>> {
public:
    TaskDuplicatorFeature()
        : FunctionFeature("original")
    {
        add_option<int>("copies", "number of task copies", "1");
    }
};

class GoalDecompositionFeature
    : public SharedFunctionFeature<
          SubtaskGenerator,
          make_shared_from_arg_tuples<GoalDecomposition, FactOrderArgs>> {
public:
    GoalDecompositionFeature()
        : FunctionFeature("goals")
    {
        add_fact_order_option(*this);
    }
};

class LandmarkDecompositionFeature
    : public SharedFunctionFeature<
          SubtaskGenerator,
          make_shared_from_arg_tuples<
              LandmarkDecomposition,
              std::shared_ptr<TaskDependentFactory<MutexInformation>>,
              FactOrderArgs,
              bool>> {
public:
    LandmarkDecompositionFeature()
        : FunctionFeature("landmarks")
    {
        add_option<std::shared_ptr<TaskDependentFactory<MutexInformation>>>(
            "mutexes",
            "factory for mutexes",
            "mutexes_from_file(\"output.mutexes\")");
        add_fact_order_option(*this);
        add_option<bool>(
            "combine_facts",
            "combine landmark facts with domain abstraction",
            "true");
    }
};
} // namespace

namespace downward::cli::cartesian_abstractions {

void add_subtask_generators_features(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<TaskDuplicatorFeature>();
    raw_registry.insert_feature_plugin<GoalDecompositionFeature>();
    raw_registry.insert_feature_plugin<LandmarkDecompositionFeature>();

    raw_registry.insert_enum_plugin<FactOrder>(
        {{"original", "according to their (internal) variable index"},
         {"random", "according to a random permutation"},
         {"hadd_up", "according to their h^add value, lowest first"},
         {"hadd_down", "according to their h^add value, highest first "}});
}

} // namespace downward::cli::cartesian_abstractions
