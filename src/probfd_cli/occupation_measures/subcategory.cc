#include "probfd_cli/occupation_measures/subcategory.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/utils/logging_options.h"

#include "downward_cli/lp/lp_solver_options.h"

#include "probfd/occupation_measures/higher_order_pom_constraint_generator.h"
#include "probfd/occupation_measures/pho_constraint_generator.h"
#include "probfd/occupation_measures/pom_constraint_generator.h"
#include "probfd/occupation_measures/roc_constraint_generator.h"

#include "probfd/heuristics/occupation_measure_heuristic.h"

#include "probfd/pdbs/pattern_collection_generator.h"

#include "probfd/task_heuristic_factory.h"

#include "downward/utils/markup.h"
#include "probfd/occupation_measures/union_constraint_generator.h"

#include <memory>
#include <string>

using namespace downward;
using namespace utils;

using namespace probfd;
using namespace probfd::heuristics;
using namespace probfd::pdbs;
using namespace probfd::occupation_measures;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::utils::get_log_arguments;

using downward::cli::lp::document_lp_solver_notes;
using downward::cli::lp::get_lp_solver_argument;
using downward::cli::lp::LPSolverArgs;

namespace {
constexpr auto create_hroc_factory = [](downward::utils::Verbosity,
                                        LPSolverArgs lp_solver_args) {
    return make_shared_from_arg_tuples<OccupationMeasureHeuristicFactory>(
        std::move(lp_solver_args),
        std::make_shared<ROCConstraintGeneratorFactory>());
};

class HROCFactoryFeature
    : public SharedFunctionFeature<TaskHeuristicFactory, create_hroc_factory> {
public:
    HROCFactoryFeature()
        : FunctionFeature("hroc", get_log_arguments(), get_lp_solver_argument())
    {
        document_title("Regrouped operator-counting heuristic");
        document_synopsis(
            "For details, see" +
            format_conference_reference(
                {"Felipe Trevizan", "Sylvie Thiebaux", "Patrik Haslum"},
                "Occupation Measure Heuristics for Probabilistic Planning",
                "https://ojs.aaai.org/index.php/ICAPS/article/view/13840",
                "Proceedings of 27th International Conference on Automated"
                "Planning and Scheduling (ICAPS 2017)",
                "306-315",
                "AAAI Press",
                "2017"));

        document_language_support("conditional effects", "not supported");
        document_language_support("axioms", "not supported");

        document_property("admissible", "yes");
        document_property("consistent", "yes");

        document_lp_solver_notes(*this);
    }
};

constexpr auto create_hpom_factory = [](downward::utils::Verbosity,
                                        LPSolverArgs lp_solver_args) {
    return make_shared_from_arg_tuples<OccupationMeasureHeuristicFactory>(
        std::move(lp_solver_args),
        std::make_shared<POMConstraintGeneratorFactory>());
};

class HPOMFactoryFeature
    : public SharedFunctionFeature<TaskHeuristicFactory, create_hpom_factory> {
public:
    HPOMFactoryFeature()
        : FunctionFeature("hpom", get_log_arguments(), get_lp_solver_argument())
    {
        document_title("Projection Occupation Measure Heuristic");

        document_synopsis(
            "The projection occupation measure heuristic. "
            "For details, see" +
            format_conference_reference(
                {"Felipe Trevizan", "Sylvie Thiebaux", "Patrik Haslum"},
                "Occupation Measure Heuristics for Probabilistic Planning",
                "https://ojs.aaai.org/index.php/ICAPS/article/view/13840",
                "Proceedings of 27th International Conference on Automated"
                "Planning and Scheduling (ICAPS 2017)",
                "306-315",
                "AAAI Press",
                "2017"));

        document_language_support("conditional effects", "not supported");
        document_language_support("axioms", "not supported");

        document_property("admissible", "yes");
        document_property("consistent", "yes");

        document_lp_solver_notes(*this);
    }
};

constexpr auto create_hohpom_factory = [](downward::utils::Verbosity,
                                          LPSolverArgs lp_solver_args,
                                          int projection_size) {
    return make_shared_from_arg_tuples<OccupationMeasureHeuristicFactory>(
        std::move(lp_solver_args),
        std::make_shared<HigherOrderPOMConstraintGeneratorFactory>(
            projection_size));
};

class HOHPOMFactoryFeature
    : public SharedFunctionFeature<
          TaskHeuristicFactory,
          create_hohpom_factory> {
public:
    HOHPOMFactoryFeature()
        : FunctionFeature(
              "hpom_ho",
              get_log_arguments(),
              get_lp_solver_argument(),
              Argument("projection_size", "The size of the projections", "1"))
    {
        document_title("Higher-Order Projection Occupation Measure Heuristic");
        document_synopsis(
            "The projection occupation measure heuristic with general "
            "projections"
            "beyond atomic projections. "
            "For details, see" +
            format_conference_reference(
                {"Felipe Trevizan", "Sylvie Thiebaux", "Patrik Haslum"},
                "Occupation Measure Heuristics for Probabilistic Planning",
                "https://ojs.aaai.org/index.php/ICAPS/article/view/13840",
                "Proceedings of 27th International Conference on Automated"
                "Planning and Scheduling (ICAPS 2017)",
                "306-315",
                "AAAI Press",
                "2017"));

        document_language_support("conditional effects", "not supported");
        document_language_support("axioms", "not supported");

        document_property("admissible", "yes");
        document_property("consistent", "yes");

        document_lp_solver_notes(*this);
    }
};

constexpr auto create_hpho_factory =
    [](downward::utils::Verbosity,
       LPSolverArgs lp_solver_args,
       std::shared_ptr<PatternCollectionGenerator> patterns) {
        return make_shared_from_arg_tuples<OccupationMeasureHeuristicFactory>(
            std::move(lp_solver_args),
            std::make_shared<PHOConstraintGeneratorFactory>(
                std::move(patterns),
                false));
    };

class HPHOFactoryFeature
    : public SharedFunctionFeature<TaskHeuristicFactory, create_hpho_factory> {
public:
    HPHOFactoryFeature()
        : FunctionFeature(
              "hpho",
              get_log_arguments(),
              get_lp_solver_argument(),
              Argument(
                  "patterns",
                  "The pattern generator used to construct the PDB collection "
                  "which "
                  "is subject to post-hoc optimization.",
                  "pdbs::systematic(pattern_max_size=2)"))
    {
        document_title("Post-hoc Optimization Heuristic");

        document_language_support("conditional effects", "not supported");
        document_language_support("axioms", "not supported");

        document_property("admissible", "yes");
        document_property("consistent", "yes");

        document_lp_solver_notes(*this);
    }
};

constexpr auto create_hspho_factory =
    [](downward::utils::Verbosity,
       LPSolverArgs lp_solver_args,
       std::shared_ptr<PatternCollectionGenerator> patterns) {
        return make_shared_from_arg_tuples<OccupationMeasureHeuristicFactory>(
            std::move(lp_solver_args),
            std::make_shared<PHOConstraintGeneratorFactory>(
                std::move(patterns),
                true));
    };

class HSPHOFactoryFeature
    : public SharedFunctionFeature<TaskHeuristicFactory, create_hspho_factory> {
public:
    HSPHOFactoryFeature()
        : FunctionFeature(
              "hspho",
              get_log_arguments(),
              get_lp_solver_argument(),
              Argument(
                  "patterns",
                  "The pattern generator used to construct the PDB collection "
                  "which "
                  "is subject to post-hoc optimization.",
                  "pdbs::systematic(pattern_max_size=2)"))
    {
        document_title("Saturated Post-hoc Optimization Heuristic");

        document_language_support("conditional effects", "not supported");
        document_language_support("axioms", "not supported");

        document_property("admissible", "yes");
        document_property("consistent", "yes");

        document_lp_solver_notes(*this);
    }
};

constexpr auto create_hocm_factory =
    [](downward::utils::Verbosity,
       LPSolverArgs lp_solver_args,
       std::shared_ptr<ConstraintGeneratorFactory> constraints) {
        return make_shared_from_arg_tuples<OccupationMeasureHeuristicFactory>(
            std::move(lp_solver_args),
            std::move(constraints));
    };

class HOCMFactoryFeature
    : public SharedFunctionFeature<TaskHeuristicFactory, create_hocm_factory> {
public:
    HOCMFactoryFeature()
        : FunctionFeature(
              "hocm",
              get_log_arguments(),
              get_lp_solver_argument(),
              Argument("constraints", "The constraints factory."))
    {
        document_title("Configurable occupation measure heuristic");

        document_lp_solver_notes(*this);
    }
};

class POMConstraintsFeature
    : public SharedFunctionFeature<
          ConstraintGeneratorFactory,
          make_shared_from_arg_tuples<POMConstraintGeneratorFactory>> {
public:
    POMConstraintsFeature()
        : FunctionFeature("pom_constraints")
    {
        document_title("pom constraints factory");
    }
};

class ROCConstraintsFeature
    : public SharedFunctionFeature<
          ConstraintGeneratorFactory,
          make_shared_from_arg_tuples<ROCConstraintGeneratorFactory>> {
public:
    ROCConstraintsFeature()
        : FunctionFeature("roc_constraints")
    {
        document_title("roc constraints factory");
    }
};

constexpr auto create_pho_constraints =
    [](std::shared_ptr<PatternCollectionGenerator> patterns) {
        return std::make_shared<PHOConstraintGeneratorFactory>(
            std::move(patterns),
            false);
    };

class PHOConstraintsFeature
    : public SharedFunctionFeature<
          ConstraintGeneratorFactory,
          create_pho_constraints> {
public:
    PHOConstraintsFeature()
        : FunctionFeature(
              "pho_constraints",
              Argument(
                  "patterns",
                  "The pattern generator used to construct the PDB collection "
                  "which "
                  "is subject to post-hoc optimization.",
                  "pdbs::systematic(pattern_max_size=2)"))
    {
        document_title("pho constraints factory");
    }
};

constexpr auto create_spho_constraints =
    [](std::shared_ptr<PatternCollectionGenerator> patterns) {
        return std::make_shared<PHOConstraintGeneratorFactory>(
            std::move(patterns),
            true);
    };

class SPHOConstraintsFeature
    : public SharedFunctionFeature<
          ConstraintGeneratorFactory,
          create_spho_constraints> {
public:
    SPHOConstraintsFeature()
        : FunctionFeature(
              "spho_constraints",
              Argument(
                  "patterns",
                  "The pattern generator used to construct the PDB collection "
                  "which "
                  "is subject to post-hoc optimization.",
                  "pdbs::systematic(pattern_max_size=2)"))
    {
        document_title("spho constraints factory");
    }
};

class UnionConstraintsFeature
    : public SharedFunctionFeature<
          ConstraintGeneratorFactory,
          make_shared_from_arg_tuples<
              UnionConstraintGeneratorFactory,
              std::vector<std::shared_ptr<ConstraintGeneratorFactory>>>> {
public:
    UnionConstraintsFeature()
        : FunctionFeature(
              "union_constraints",
              Argument("factories", "Nested factories."))
    {
        document_title("union of constraints factory");
    }
};

} // namespace

namespace probfd::cli::occupation_measures {

void add_occupation_measure_heuristics_features(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<HROCFactoryFeature>(
        "probfd",
        "occupation_measures");
    raw_registry.insert_feature_plugin<HPOMFactoryFeature>(
        "probfd",
        "occupation_measures");
    raw_registry.insert_feature_plugin<HOHPOMFactoryFeature>(
        "probfd",
        "occupation_measures");
    raw_registry.insert_feature_plugin<HPHOFactoryFeature>(
        "probfd",
        "occupation_measures");
    raw_registry.insert_feature_plugin<HSPHOFactoryFeature>(
        "probfd",
        "occupation_measures");

    raw_registry.insert_feature_plugin<HOCMFactoryFeature>(
        "probfd",
        "occupation_measures");
    raw_registry.insert_feature_plugin<POMConstraintsFeature>(
        "probfd",
        "occupation_measures");
    raw_registry.insert_feature_plugin<ROCConstraintsFeature>(
        "probfd",
        "occupation_measures");
    raw_registry.insert_feature_plugin<PHOConstraintsFeature>(
        "probfd",
        "occupation_measures");
    raw_registry.insert_feature_plugin<SPHOConstraintsFeature>(
        "probfd",
        "occupation_measures");
    raw_registry.insert_feature_plugin<UnionConstraintsFeature>(
        "probfd",
        "occupation_measures");
}

} // namespace probfd::cli::occupation_measures