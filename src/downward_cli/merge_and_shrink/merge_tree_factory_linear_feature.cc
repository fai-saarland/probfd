#include "downward_cli/merge_and_shrink/merge_tree_factory_linear_feature.h"

#include "downward_cli/merge_and_shrink/merge_tree_options.h"
#include "downward_cli/utils/rng_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/merge_and_shrink/merge_tree_factory_linear.h"

#include "downward/task_utils/task_variable_order_factory.h"
#include "downward/task_utils/variable_order.h"

#include "downward/utils/markup.h"
#include "downward/utils/rng.h"

using namespace std;
using namespace downward::utils;
using namespace downward::merge_and_shrink;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::merge_and_shrink::get_merge_tree_arguments;
using downward::cli::merge_and_shrink::MergeTreeArgs;

using downward::cli::utils::get_rng_arguments;
using downward::cli::utils::RNGArgs;

namespace {
class MergeTreeFactoryLinearFeature
    : public SharedFunctionFeature<
          MergeTreeFactory,
          construct_shared<
              MergeTreeFactoryLinear,
              std::shared_ptr<downward::merge_and_shrink::MergeUpdateStrategy>,
              std::shared_ptr<
                  downward::variable_order::TaskVariableOrderFactory>>> {
public:
    MergeTreeFactoryLinearFeature()
        : FunctionFeature(
              "linear",
              get_merge_tree_arguments(),
              Argument(
                  "variable_order",
                  "the order in which atomic transition systems are merged",
                  "vorder_cg_goal_level()"))
    {
        document_title("Linear merge trees");
        document_synopsis(
            "These merge trees implement several linear merge orders, which "
            "are described in the paper:" +
            format_conference_reference(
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
          downward::variable_order::TaskVariableOrderFactory,
          downward::variable_order::create_variable_order_level_factory> {
public:
    TaskVariableOrderFactoryLevelFeature()
        : FunctionFeature("vorder_level")
    {
        document_title("Level variable order");
        document_synopsis(
            "Variables are ordered according to their level in the causal "
            "graph.");
    }
};

constexpr auto create_task_variable_order_factory_reverse_level = []() {
    return downward::variable_order::
        create_variable_order_reverse_level_factory();
};

class TaskVariableOrderFactoryReverseLevelFeature
    : public SharedFunctionFeature<
          downward::variable_order::TaskVariableOrderFactory,
          create_task_variable_order_factory_reverse_level> {
public:
    TaskVariableOrderFactoryReverseLevelFeature()
        : FunctionFeature("vorder_reverse_level")
    {
        document_title("Reverse-level variable order");
        document_synopsis(
            "Variables are ordered reverse to their level in the causal "
            "graph.");
    }
};

class TaskVariableOrderFactoryRandomFeature
    : public SharedFunctionFeature<
          downward::variable_order::TaskVariableOrderFactory,
          downward::variable_order::create_variable_order_random_factory> {
public:
    TaskVariableOrderFactoryRandomFeature()
        : FunctionFeature("vorder_random", get_rng_arguments())
    {
        document_title("Random variable order");
        document_synopsis("Variables are ordered randomly.");
    }
};

constexpr auto create_task_variable_order_factory_cg_goal_level = []() {
    return downward::variable_order::
        create_variable_order_cg_goal_level_factory();
};

class TaskVariableOrderFactoryCGGoalLevelFeature
    : public SharedFunctionFeature<
          downward::variable_order::TaskVariableOrderFactory,
          create_task_variable_order_factory_cg_goal_level> {
public:
    TaskVariableOrderFactoryCGGoalLevelFeature()
        : FunctionFeature("vorder_cg_goal_level")
    {
        document_title("CG-Goal-Level variable order");
        document_synopsis(
            "Variables are prioritized first if they have an arc to a "
            "previously added variable, second if their goal value is defined "
            "and third according to their level in the causal graph.");
    }
};

constexpr auto create_task_variable_order_factory_goal_cg_level = []() {
    return downward::variable_order::
        create_variable_order_goal_cg_level_factory();
};

class TaskVariableOrderFactoryGoalCGLevelFeature
    : public SharedFunctionFeature<
          downward::variable_order::TaskVariableOrderFactory,
          create_task_variable_order_factory_goal_cg_level> {
public:
    TaskVariableOrderFactoryGoalCGLevelFeature()
        : FunctionFeature("vorder_goal_cg_level")
    {
        document_title("Goal-CG-Level variable order");
        document_synopsis(
            "Variables are prioritized first if their goal value is defined, "
            "second if they have an arc to a previously added variable, and "
            "third according to their level in the causal graph.");
    }
};

constexpr auto create_task_variable_order_factory_goal_cg_random =
    [](RNGArgs rng_args) {
        return downward::variable_order::
            create_variable_order_cg_goal_random_factory(
                get<0>(std::move(rng_args)));
    };

class TaskVariableOrderFactoryGoalCGRandomFeature
    : public SharedFunctionFeature<
          downward::variable_order::TaskVariableOrderFactory,
          create_task_variable_order_factory_goal_cg_random> {
public:
    TaskVariableOrderFactoryGoalCGRandomFeature()
        : FunctionFeature("vorder_cg_goal_random", get_rng_arguments())
    {
        document_title("CG-Goal-Random variable order");
        document_synopsis(
            "Variables are prioritized first if they have an arc to a "
            "previously added variable, second if their goal value is defined "
            "and third randomly.");
    }
};

} // namespace

namespace downward::cli::merge_and_shrink {

void add_merge_tree_factory_linear_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<MergeTreeFactoryLinearFeature>(
        "downward",
        "merge_and_shrink");

    raw_registry.insert_type_information<
        downward::variable_order::TaskVariableOrderFactory>(
        "TaskVariableOrderFactory");

    raw_registry.insert_feature_plugin<TaskVariableOrderFactoryLevelFeature>(
        "downward",
        "merge_and_shrink");
    raw_registry
        .insert_feature_plugin<TaskVariableOrderFactoryReverseLevelFeature>(
            "downward",
            "merge_and_shrink");
    raw_registry.insert_feature_plugin<TaskVariableOrderFactoryRandomFeature>(
        "downward",
        "merge_and_shrink");
    raw_registry
        .insert_feature_plugin<TaskVariableOrderFactoryCGGoalLevelFeature>(
            "downward",
            "merge_and_shrink");
    raw_registry
        .insert_feature_plugin<TaskVariableOrderFactoryGoalCGLevelFeature>(
            "downward",
            "merge_and_shrink");
    raw_registry
        .insert_feature_plugin<TaskVariableOrderFactoryGoalCGRandomFeature>(
            "downward",
            "merge_and_shrink");
}

} // namespace downward::cli::merge_and_shrink
