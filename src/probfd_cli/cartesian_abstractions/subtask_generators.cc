#include "probfd_cli/cartesian_abstractions/subtask_generators.h"

#include "language/plugins/plugin.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/utils/rng_options.h"

#include "probfd/cartesian_abstractions/subtask_generators.h"

using namespace downward;
using namespace utils;

using namespace downward::cli;

using namespace language;
using namespace language::plugins;

using namespace probfd::cartesian_abstractions;

using downward::cli::utils::add_rng_options_to_feature;
using downward::cli::utils::get_rng_arguments_from_options;
using downward::cli::utils::RNGArgs;

namespace {
class TaskDuplicatorFeature
    : public SharedFunctionFeature<
          SubtaskGenerator,
          make_shared_from_arg_tuples<TaskDuplicator, int>> {
public:
    TaskDuplicatorFeature()
        : FunctionFeature("pcegar_original")
    {
        add_option<int>("copies", "number of task copies", "1");
    }
};

class GoalDecompositionFeature
    : public SharedFunctionFeature<
          SubtaskGenerator,
          make_shared_from_arg_tuples<GoalDecomposition, FactOrder, RNGArgs>> {
public:
    GoalDecompositionFeature()
        : FunctionFeature("pcegar_goals")
    {
        add_option<FactOrder>(
            "order",
            "ordering of goal or landmark facts",
            "hadd_down");
        add_rng_options_to_feature(*this);
    }
};

class LandmarkDecompositionFeature
    : public SharedFunctionFeature<
          SubtaskGenerator,
          make_shared_from_arg_tuples<
              LandmarkDecomposition,
              std::shared_ptr<TaskDependentFactory<MutexInformation>>,
              FactOrder,
              RNGArgs,
              bool>> {
public:
    LandmarkDecompositionFeature()
        : FunctionFeature("pcegar_landmarks")
    {
        add_option<std::shared_ptr<TaskDependentFactory<MutexInformation>>>(
            "mutexes",
            "factory for mutexes",
            "mutexes_from_file(\"output.mutexes\")");
        add_option<FactOrder>(
            "order",
            "ordering of goal or landmark facts",
            "hadd_down");
        add_rng_options_to_feature(*this);
        add_option<bool>(
            "combine_facts",
            "combine landmark facts with domain abstraction",
            "true");
    }
};

} // namespace

namespace probfd::cli::cartesian_abstractions {

void add_subtask_generator_features(RawRegistry& raw_registry)
{
    auto& category = raw_registry.insert_category_plugin<SubtaskGenerator>(
        "PSubtaskGenerator");
    category.document_synopsis(
        "Subtask generator (used by the CEGAR heuristic).");

    raw_registry.insert_feature_plugin<TaskDuplicatorFeature>();
    raw_registry.insert_feature_plugin<GoalDecompositionFeature>();
    raw_registry.insert_feature_plugin<LandmarkDecompositionFeature>();

    raw_registry.insert_enum_plugin<FactOrder>(
        {{"original", "according to their (internal) variable index"},
         {"random", "according to a random permutation"},
         {"hadd_up", "according to their h^add value, lowest first"},
         {"hadd_down", "according to their h^add value, highest first "}});
}

} // namespace probfd::cli::cartesian_abstractions
