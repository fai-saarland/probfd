#include "downward_cli/cartesian_abstractions/subtask_generators_features.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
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
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::utils::get_rng_arguments;

namespace {
using FactOrderArgs =
    tuple<FactOrder, std::shared_ptr<downward::utils::RandomNumberGenerator>>;

ArgumentGroup<tuple_size_v<FactOrderArgs>> get_fact_order_arguments()
{
    return join_arguments(
        Argument(
            "order",
            "ordering of goal or landmark facts",
            "downward::cartesian_abstractions::FactOrder::hadd_down"),
        get_rng_arguments());
}

class TaskDuplicatorFeature
    : public SharedFunctionFeature<
          SubtaskGenerator,
          construct_shared<TaskDuplicator, int>> {
public:
    TaskDuplicatorFeature()
        : FunctionFeature(
              "original",
              Argument("copies", "number of task copies", "1"))
    {
    }
};

class GoalDecompositionFeature
    : public SharedFunctionFeature<
          SubtaskGenerator,
          construct_shared<
              GoalDecomposition,
              FactOrder,
              std::shared_ptr<downward::utils::RandomNumberGenerator>>> {
public:
    GoalDecompositionFeature()
        : FunctionFeature("goals", get_fact_order_arguments())
    {
    }
};

class LandmarkDecompositionFeature
    : public SharedFunctionFeature<
          SubtaskGenerator,
          construct_shared<
              LandmarkDecomposition,
              std::shared_ptr<TaskDependentFactory<MutexInformation>>,
              FactOrder,
              std::shared_ptr<downward::utils::RandomNumberGenerator>,
              bool>> {
public:
    LandmarkDecompositionFeature()
        : FunctionFeature(
              "landmark_decomposition",
              Argument(
                  "mutexes",
                  "factory for mutexes",
                  "downward::mutexes::mutexes_from_file(\"output.mutexes\")"),
              get_fact_order_arguments(),
              Argument(
                  "combine_facts",
                  "combine landmark facts with domain abstraction",
                  "true"))
    {
    }
};
} // namespace

namespace downward::cli::cartesian_abstractions {

void add_subtask_generators_features(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<TaskDuplicatorFeature>(
        "downward",
        "cartesian_abstractions");
    raw_registry.insert_feature_plugin<GoalDecompositionFeature>(
        "downward",
        "cartesian_abstractions");
    raw_registry.insert_feature_plugin<LandmarkDecompositionFeature>(
        "downward",
        "cartesian_abstractions");

    raw_registry.insert_enum_information<FactOrder>(
        {"downward", "cartesian_abstractions", "FactOrder"},
        {{"enum_original", "according to their (internal) variable index"},
         {"enum_random", "according to a random permutation"},
         {"hadd_up", "according to their h^add value, lowest first"},
         {"hadd_down", "according to their h^add value, highest first "}});
}

} // namespace downward::cli::cartesian_abstractions
