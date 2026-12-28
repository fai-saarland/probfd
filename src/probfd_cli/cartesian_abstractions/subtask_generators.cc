#include "probfd_cli/cartesian_abstractions/subtask_generators.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/utils/rng_options.h"

#include "probfd/cartesian_abstractions/subtask_generators.h"

using namespace downward;
using namespace utils;

using namespace downward::cli;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using namespace probfd::cartesian_abstractions;

using downward::cli::utils::get_rng_arguments;
using downward::cli::utils::RNGArgs;

namespace {
class TaskDuplicatorFeature
    : public SharedFunctionFeature<
          SubtaskGenerator,
          construct_shared<TaskDuplicator, int>> {
public:
    TaskDuplicatorFeature()
        : FunctionFeature(
              "cegar_original",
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
        : FunctionFeature(
              "cegar_goals",
              Argument(
                  "order",
                  "ordering of goal or landmark facts",
                  "probfd::cartesian_abstractions::FactOrder::hadd_down"),
              get_rng_arguments())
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
              "cegar_landmarks",
              Argument(
                  "mutexes",
                  "factory for mutexes",
                  "downward::mutexes::mutexes_from_file(\"output.mutexes\")"),
              Argument(
                  "order",
                  "ordering of goal or landmark facts",
                  "probfd::cartesian_abstractions::FactOrder::hadd_down"),
              get_rng_arguments(),
              Argument(
                  "combine_facts",
                  "combine landmark facts with domain abstraction",
                  "true"))
    {
    }
};

} // namespace

namespace probfd::cli::cartesian_abstractions {

void add_subtask_generator_features(RawRegistry& raw_registry)
{
    auto& category = raw_registry.insert_type_information<SubtaskGenerator>(
        "PSubtaskGenerator");
    category.document_synopsis(
        "Subtask generator (used by the CEGAR heuristic).");

    raw_registry.insert_feature_plugin<TaskDuplicatorFeature>(
        "probfd",
        "cartesian_abstractions");
    raw_registry.insert_feature_plugin<GoalDecompositionFeature>(
        "probfd",
        "cartesian_abstractions");
    raw_registry.insert_feature_plugin<LandmarkDecompositionFeature>(
        "probfd",
        "cartesian_abstractions");

    raw_registry.insert_enum_information<FactOrder>(
        {"probfd", "cartesian_abstractions", "FactOrder"},
        {{"enum_original", "according to their (internal) variable index"},
         {"enum_random", "according to a random permutation"},
         {"hadd_up", "according to their h^add value, lowest first"},
         {"hadd_down", "according to their h^add value, highest first "}});
}

} // namespace probfd::cli::cartesian_abstractions
