#include "probfd_cli/merge_and_shrink/merge_strategies/merge_tree_factory_linear.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "probfd_cli/merge_and_shrink/merge_strategies/merge_tree_factory_options.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_tree_factory_linear.h"

#include "probfd/merge_and_shrink/factored_transition_system.h"
#include "probfd/merge_and_shrink/merge_strategies/task_variable_order_factory.h"
#include "probfd/merge_and_shrink/transition_system.h"

#include "downward_cli/utils/rng_options.h"

#include "downward/utils/markup.h"
#include "downward/utils/rng.h"

using namespace std;

using namespace downward;
using namespace downward::utils;

using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::merge_strategies;
using namespace probfd::cli::merge_and_shrink;
using namespace probfd::cli::merge_and_shrink::merge_strategies;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::utils::get_rng_arguments;
using downward::cli::utils::RNGArgs;

namespace {
class MergeTreeFactoryLinearFeature
    : public SharedFunctionFeature<
          MergeTreeFactory,
          construct_shared<
              MergeTreeFactoryLinear,
              std::shared_ptr<downward::merge_and_shrink::MergeUpdateStrategy>,
              shared_ptr<TaskVariableOrderFactory>>> {
public:
    MergeTreeFactoryLinearFeature()
        : FunctionFeature(
              "linear",
              get_merge_tree_factory_arguments(),
              Argument(
                  "variable_order",
                  "the order in which atomic transition systems are merged",
                  "cg_goal_level()"))
    {
        document_title("Linear merge trees");
        document_synopsis(
            "These merge trees implement several linear merge orders, which "
            "are described in the paper:" +
            utils::format_conference_reference(
                {"Malte Helmert", "Patrik Haslum", "Joerg Hoffmann"},
                "Flexible Abstraction Heuristics for Optimal Sequential "
                "Planning",
                "https://ai.dmi.unibas.ch/papers/helmert-et-al-icaps2007.pdf",
                "Proceedings of the Seventeenth International Conference on"
                " Automated Planning and Scheduling (ICAPS 2007)",
                "176-183",
                "AAAI Press",
                "2007"));
    }
};

class TaskVariableOrderFactoryLevelFeature
    : public SharedFunctionFeature<
          TaskVariableOrderFactory,
          create_variable_order_level_factory> {
public:
    TaskVariableOrderFactoryLevelFeature()
        : FunctionFeature("level")
    {
        document_title("Level variable order");
        document_synopsis(
            "Variables are ordered according to their level in the causal "
            "graph.");
    }
};

class TaskVariableOrderFactoryReverseLevelFeature
    : public SharedFunctionFeature<
          TaskVariableOrderFactory,
          create_variable_order_reverse_level_factory> {
public:
    TaskVariableOrderFactoryReverseLevelFeature()
        : FunctionFeature("reverse_level")
    {
        document_title("Reverse-level variable order");
        document_synopsis(
            "Variables are ordered reverse to their level in the causal "
            "graph.");
    }
};

class TaskVariableOrderFactoryRandomFeature
    : public SharedFunctionFeature<
          TaskVariableOrderFactory,
          create_variable_order_random_factory> {
public:
    TaskVariableOrderFactoryRandomFeature()
        : FunctionFeature("random", get_rng_arguments())
    {
        document_title("Random variable order");
        document_synopsis("Variables are ordered randomly.");
    }
};

class TaskVariableOrderFactoryCGGoalLevelFeature
    : public SharedFunctionFeature<
          TaskVariableOrderFactory,
          create_variable_order_cg_goal_level_factory> {
public:
    TaskVariableOrderFactoryCGGoalLevelFeature()
        : FunctionFeature("cg_goal_level")
    {
        document_title("CG-Goal-Level variable order");
        document_synopsis(
            "Variables are prioritized first if they have an arc to a "
            "previously added variable, second if their goal value is defined "
            "and third according to their level in the causal graph.");
    }
};

class TaskVariableOrderFactoryGoalCGLevelFeature
    : public SharedFunctionFeature<
          TaskVariableOrderFactory,
          create_variable_order_goal_cg_level_factory> {
public:
    TaskVariableOrderFactoryGoalCGLevelFeature()
        : FunctionFeature("goal_cg_level")
    {
        document_title("Goal-CG-Level variable order");
        document_synopsis(
            "Variables are prioritized first if their goal value is defined, "
            "second if they have an arc to a previously added variable, and "
            "third according to their level in the causal graph.");
    }
};

class TaskVariableOrderFactoryGoalCGRandomFeature
    : public SharedFunctionFeature<
          TaskVariableOrderFactory,
          create_variable_order_cg_goal_random_factory> {
public:
    TaskVariableOrderFactoryGoalCGRandomFeature()
        : FunctionFeature("cg_goal_random", get_rng_arguments())
    {
        document_title("CG-Goal-Random variable order");
        document_synopsis(
            "Variables are prioritized first if they have an arc to a "
            "previously added variable, second if their goal value is defined "
            "and third randomly.");
    }
};

} // namespace

namespace probfd::cli::merge_and_shrink::merge_strategies {

void add_merge_tree_factory_linear_feature(Registry& registry)
{
    registry.insert_feature_plugin<MergeTreeFactoryLinearFeature>(
        "probfd",
        "merge_and_shrink");

    registry.insert_type_information<TaskVariableOrderFactory>(
        "PTaskVariableOrderFactory");

    registry.insert_feature_plugin<TaskVariableOrderFactoryLevelFeature>(
        "probfd",
        "merge_and_shrink");
    registry.insert_feature_plugin<TaskVariableOrderFactoryReverseLevelFeature>(
        "probfd",
        "merge_and_shrink");
    registry.insert_feature_plugin<TaskVariableOrderFactoryRandomFeature>(
        "probfd",
        "merge_and_shrink");
    registry.insert_feature_plugin<TaskVariableOrderFactoryCGGoalLevelFeature>(
        "probfd",
        "merge_and_shrink");
    registry.insert_feature_plugin<TaskVariableOrderFactoryGoalCGLevelFeature>(
        "probfd",
        "merge_and_shrink");
    registry.insert_feature_plugin<TaskVariableOrderFactoryGoalCGRandomFeature>(
        "probfd",
        "merge_and_shrink");
}

} // namespace probfd::cli::merge_and_shrink
