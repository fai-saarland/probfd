#include "probfd_cli/merge_and_shrink/merge_strategies/merge_tree_factory_linear.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "probfd_cli/merge_and_shrink/merge_strategies/merge_tree_factory_options.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_tree_factory_linear.h"

#include "probfd/merge_and_shrink/factored_transition_system.h"
#include "probfd/merge_and_shrink/merge_strategies/factor_order_factory.h"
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
              shared_ptr<FactorOrderFactory>>> {
public:
    MergeTreeFactoryLinearFeature()
        : FunctionFeature(
              "linear",
              get_merge_tree_factory_arguments(),
              Argument(
                  "variable_order",
                  "the order in which the transition systems are merged",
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

class FactorOrderFactoryLevelFeature
    : public SharedFunctionFeature<
          FactorOrderFactory,
          create_factor_order_level_factory> {
public:
    FactorOrderFactoryLevelFeature()
        : FunctionFeature("level")
    {
        document_title("Level factor order");
        document_synopsis("Factors are ordered by ascending index.");
    }
};

class FactorOrderFactoryReverseLevelFeature
    : public SharedFunctionFeature<
          FactorOrderFactory,
          create_factor_order_reverse_level_factory> {
public:
    FactorOrderFactoryReverseLevelFeature()
        : FunctionFeature("reverse_level")
    {
        document_title("Reverse-level factor order");
        document_synopsis("Factors are ordered by descending index.");
    }
};

class FactorOrderFactoryRandomFeature
    : public SharedFunctionFeature<
          FactorOrderFactory,
          create_factor_order_random_factory> {
public:
    FactorOrderFactoryRandomFeature()
        : FunctionFeature("random", get_rng_arguments())
    {
        document_title("Random factor order");
        document_synopsis("Factors are ordered randomly.");
    }
};

class FactorOrderFactoryCGGoalLevelFeature
    : public SharedFunctionFeature<
          FactorOrderFactory,
          create_factor_order_cg_goal_level_factory> {
public:
    FactorOrderFactoryCGGoalLevelFeature()
        : FunctionFeature("cg_goal_level")
    {
        document_title("CG-Goal-Level factor order");
        document_synopsis(
            "Factors are prioritized first if they have an arc to a "
            "previously added factor, second if they have a non-goal state "
            "and third by ascending index.");
    }
};

class FactorOrderFactoryGoalCGLevelFeature
    : public SharedFunctionFeature<
          FactorOrderFactory,
          create_factor_order_goal_cg_level_factory> {
public:
    FactorOrderFactoryGoalCGLevelFeature()
        : FunctionFeature("goal_cg_level")
    {
        document_title("Goal-CG-Level factor order");
        document_synopsis(
            "Factors are prioritized first if they have a non-goal state, "
            "second if they have an arc to a previously added factor, and "
            "third by ascending index.");
    }
};

class FactorOrderFactoryGoalCGRandomFeature
    : public SharedFunctionFeature<
          FactorOrderFactory,
          create_factor_order_cg_goal_random_factory> {
public:
    FactorOrderFactoryGoalCGRandomFeature()
        : FunctionFeature("cg_goal_random", get_rng_arguments())
    {
        document_title("CG-Goal-Random factor order");
        document_synopsis(
            "Factors are prioritized first if they have an arc to a "
            "previously added factor, second if they have a non-goal state "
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

    registry.insert_type_information<FactorOrderFactory>("PFactorOrderFactory");

    registry.insert_feature_plugin<FactorOrderFactoryLevelFeature>(
        "probfd",
        "merge_and_shrink");
    registry.insert_feature_plugin<FactorOrderFactoryReverseLevelFeature>(
        "probfd",
        "merge_and_shrink");
    registry.insert_feature_plugin<FactorOrderFactoryRandomFeature>(
        "probfd",
        "merge_and_shrink");
    registry.insert_feature_plugin<FactorOrderFactoryCGGoalLevelFeature>(
        "probfd",
        "merge_and_shrink");
    registry.insert_feature_plugin<FactorOrderFactoryGoalCGLevelFeature>(
        "probfd",
        "merge_and_shrink");
    registry.insert_feature_plugin<FactorOrderFactoryGoalCGRandomFeature>(
        "probfd",
        "merge_and_shrink");
}

} // namespace probfd::cli::merge_and_shrink
