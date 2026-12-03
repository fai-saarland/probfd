#include "probfd_cli/occupation_measures/subcategory.h"

#include "language/plugins/plugin.h"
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
using namespace language::plugins;

using downward::cli::utils::add_log_options_to_feature;
using downward::cli::utils::get_log_arguments_from_options;

using downward::cli::lp::add_lp_solver_option_to_feature;
using downward::cli::lp::get_lp_solver_arguments_from_options;

namespace {
class HROCFactoryFeature : public SharedTypedFeature<TaskHeuristicFactory> {
public:
    HROCFactoryFeature()
        : TypedFeature("hroc")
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

        add_log_options_to_feature(*this);
        add_lp_solver_option_to_feature(*this);
    }

    std::shared_ptr<TaskHeuristicFactory>
    create_component(const Options& options, const Context& context)
        const override
    {
        return make_shared_from_arg_tuples<OccupationMeasureHeuristicFactory>(
            get_lp_solver_arguments_from_options(context, options),
            std::make_shared<ROCConstraintGeneratorFactory>());
    }
};

class HPOMFactoryFeature : public SharedTypedFeature<TaskHeuristicFactory> {
public:
    HPOMFactoryFeature()
        : TypedFeature("hpom")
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

        add_log_options_to_feature(*this);
        add_lp_solver_option_to_feature(*this);
    }

    std::shared_ptr<TaskHeuristicFactory>
    create_component(const Options& options, const Context& context)
        const override
    {
        return make_shared_from_arg_tuples<OccupationMeasureHeuristicFactory>(
            get_lp_solver_arguments_from_options(context, options),
            std::make_shared<POMConstraintGeneratorFactory>());
    }
};

class HOHPOMFactoryFeature : public SharedTypedFeature<TaskHeuristicFactory> {
public:
    HOHPOMFactoryFeature()
        : TypedFeature("hpom_ho")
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

        add_log_options_to_feature(*this);
        add_lp_solver_option_to_feature(*this);

        add_option<int>("projection_size", "The size of the projections", "1");
    }

    std::shared_ptr<TaskHeuristicFactory>
    create_component(const Options& options, const Context& context)
        const override
    {
        return make_shared_from_arg_tuples<OccupationMeasureHeuristicFactory>(
            get_lp_solver_arguments_from_options(context, options),
            std::make_shared<HigherOrderPOMConstraintGeneratorFactory>(
                options.get<int>(context, "projection_size")));
    }
};

class HPHOFactoryFeature : public SharedTypedFeature<TaskHeuristicFactory> {
public:
    HPHOFactoryFeature()
        : TypedFeature("hpho")
    {
        document_title("Post-hoc Optimization Heuristic");

        document_language_support("conditional effects", "not supported");
        document_language_support("axioms", "not supported");

        document_property("admissible", "yes");
        document_property("consistent", "yes");

        add_log_options_to_feature(*this);
        add_lp_solver_option_to_feature(*this);

        add_option<std::shared_ptr<probfd::pdbs::PatternCollectionGenerator>>(
            "patterns",
            "The pattern generator used to construct the PDB collection which "
            "is subject to post-hoc optimization.",
            "psystematic(pattern_max_size=2)");
    }

    std::shared_ptr<TaskHeuristicFactory>
    create_component(const Options& options, const Context& context)
        const override
    {
        return make_shared_from_arg_tuples<OccupationMeasureHeuristicFactory>(
            get_lp_solver_arguments_from_options(context, options),
            std::make_shared<PHOConstraintGeneratorFactory>(
                options.get<std::shared_ptr<PatternCollectionGenerator>>(
                    context,
                    "patterns"),
                false));
    }
};

class HSPHOFactoryFeature : public SharedTypedFeature<TaskHeuristicFactory> {
public:
    HSPHOFactoryFeature()
        : TypedFeature("hspho")
    {
        document_title("Saturated Post-hoc Optimization Heuristic");

        document_language_support("conditional effects", "not supported");
        document_language_support("axioms", "not supported");

        document_property("admissible", "yes");
        document_property("consistent", "yes");

        add_log_options_to_feature(*this);
        add_lp_solver_option_to_feature(*this);

        add_option<std::shared_ptr<probfd::pdbs::PatternCollectionGenerator>>(
            "patterns",
            "The pattern generator used to construct the PDB collection which "
            "is subject to post-hoc optimization.",
            "psystematic(pattern_max_size=2)");
    }

    std::shared_ptr<TaskHeuristicFactory>
    create_component(const Options& options, const Context& context)
        const override
    {
        return make_shared_from_arg_tuples<OccupationMeasureHeuristicFactory>(
            get_lp_solver_arguments_from_options(context, options),
            std::make_shared<PHOConstraintGeneratorFactory>(
                options.get<std::shared_ptr<PatternCollectionGenerator>>(
                    context,
                    "patterns"),
                true));
    }
};

class HOCMFactoryFeature : public SharedTypedFeature<TaskHeuristicFactory> {
public:
    HOCMFactoryFeature()
        : TypedFeature("hocm")
    {
        document_title("Configurable occupation measure heuristic");

        add_log_options_to_feature(*this);
        add_lp_solver_option_to_feature(*this);

        add_option<std::shared_ptr<ConstraintGeneratorFactory>>(
            "constraints",
            "The constraints factory.",
            ArgumentInfo::NO_DEFAULT);
    }

    std::shared_ptr<TaskHeuristicFactory>
    create_component(const Options& options, const Context& context)
        const override
    {
        return make_shared_from_arg_tuples<OccupationMeasureHeuristicFactory>(
            get_lp_solver_arguments_from_options(context, options),
            options.get<std::shared_ptr<ConstraintGeneratorFactory>>(
                context,
                "constraints"));
    }
};

class POMConstraintsFeature
    : public SharedTypedFeature<ConstraintGeneratorFactory> {
public:
    POMConstraintsFeature()
        : TypedFeature("pom_constraints")
    {
        document_title("pom constraints factory");
    }

    std::shared_ptr<ConstraintGeneratorFactory>
    create_component(const Options&, const Context&) const override
    {
        return std::make_shared<POMConstraintGeneratorFactory>();
    }
};

class ROCConstraintsFeature
    : public SharedTypedFeature<ConstraintGeneratorFactory> {
public:
    ROCConstraintsFeature()
        : TypedFeature("roc_constraints")
    {
        document_title("roc constraints factory");
    }

    std::shared_ptr<ConstraintGeneratorFactory>
    create_component(const Options&, const Context&) const override
    {
        return std::make_shared<ROCConstraintGeneratorFactory>();
    }
};

class PHOConstraintsFeature
    : public SharedTypedFeature<ConstraintGeneratorFactory> {
public:
    PHOConstraintsFeature()
        : TypedFeature("pho_constraints")
    {
        document_title("pho constraints factory");

        add_option<std::shared_ptr<probfd::pdbs::PatternCollectionGenerator>>(
            "patterns",
            "The pattern generator used to construct the PDB collection which "
            "is subject to post-hoc optimization.",
            "psystematic(pattern_max_size=2)");
    }

    std::shared_ptr<ConstraintGeneratorFactory>
    create_component(const Options& options, const Context& context)
        const override
    {
        return std::make_shared<PHOConstraintGeneratorFactory>(
            options.get<std::shared_ptr<PatternCollectionGenerator>>(
                context,
                "patterns"),
            false);
    }
};

class SPHOConstraintsFeature
    : public SharedTypedFeature<ConstraintGeneratorFactory> {
public:
    SPHOConstraintsFeature()
        : TypedFeature("spho_constraints")
    {
        document_title("spho constraints factory");

        add_option<std::shared_ptr<probfd::pdbs::PatternCollectionGenerator>>(
            "patterns",
            "The pattern generator used to construct the PDB collection which "
            "is subject to post-hoc optimization.",
            "psystematic(pattern_max_size=2)");
    }

    std::shared_ptr<ConstraintGeneratorFactory>
    create_component(const Options& options, const Context& context)
        const override
    {
        return std::make_shared<PHOConstraintGeneratorFactory>(
            options.get<std::shared_ptr<PatternCollectionGenerator>>(
                context,
                "patterns"),
            true);
    }
};

class UnionConstraintsFeature
    : public SharedTypedFeature<ConstraintGeneratorFactory> {
public:
    UnionConstraintsFeature()
        : TypedFeature("union_constraints")
    {
        document_title("union of constraints factory");

        add_list_option<std::shared_ptr<ConstraintGeneratorFactory>>(
            "factories",
            "Nested factories.",
            ArgumentInfo::NO_DEFAULT);
    }

    std::shared_ptr<ConstraintGeneratorFactory>
    create_component(const Options& options, const Context& context)
        const override
    {
        return std::make_shared<UnionConstraintGeneratorFactory>(
            options.get_list<std::shared_ptr<ConstraintGeneratorFactory>>(
                context,
                "factories"));
    }
};

} // namespace

namespace probfd::cli::occupation_measures {

void add_occupation_measure_heuristics_features(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<HROCFactoryFeature>();
    raw_registry.insert_feature_plugin<HPOMFactoryFeature>();
    raw_registry.insert_feature_plugin<HOHPOMFactoryFeature>();
    raw_registry.insert_feature_plugin<HPHOFactoryFeature>();
    raw_registry.insert_feature_plugin<HSPHOFactoryFeature>();

    raw_registry.insert_feature_plugin<HOCMFactoryFeature>();
    raw_registry.insert_feature_plugin<POMConstraintsFeature>();
    raw_registry.insert_feature_plugin<ROCConstraintsFeature>();
    raw_registry.insert_feature_plugin<PHOConstraintsFeature>();
    raw_registry.insert_feature_plugin<SPHOConstraintsFeature>();
    raw_registry.insert_feature_plugin<UnionConstraintsFeature>();
}

} // namespace probfd::cli::occupation_measures