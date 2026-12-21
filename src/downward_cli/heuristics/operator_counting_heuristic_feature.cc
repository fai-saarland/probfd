#include "downward_cli/heuristics/operator_counting_heuristic_feature.h"

#include "language/plugins/plugin.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/heuristics/heuristic_options.h"

#include "downward_cli/lp/lp_solver_options.h"

#include "downward/operator_counting/operator_counting_heuristic.h"

#include "downward/utils/markup.h"

#include "downward/task_dependent_factory.h"
#include "downward/task_transformation.h"
#include "downward/utils/validation.h"

using namespace std;
using namespace downward;
using namespace downward::utils;
using namespace downward::operator_counting;

using namespace language;
using namespace language::plugins;

using downward::cli::add_heuristic_options_to_feature;
using downward::cli::get_heuristic_arguments_from_options;

using downward::cli::lp::add_lp_solver_option_to_feature;
using downward::cli::lp::get_lp_solver_arguments_from_options;

namespace {
class OperatorCountingHeuristicFactory
    : public TaskDependentFactory<Evaluator> {
    std::shared_ptr<TaskTransformation> transformation;
    bool cache_estimates;
    std::string description;
    utils::Verbosity verbosity;
    std::vector<std::shared_ptr<ConstraintGenerator>> constraint_generators;
    bool use_integer_operator_counts;
    lp::LPSolverType lp_solver;

public:
    OperatorCountingHeuristicFactory(
        shared_ptr<TaskTransformation> transformation,
        bool cache_estimates,
        string description,
        utils::Verbosity verbosity,
        std::vector<std::shared_ptr<ConstraintGenerator>> constraint_generators,
        bool use_integer_operator_counts,
        lp::LPSolverType lp_solver)
        : transformation(std::move(transformation))
        , cache_estimates(cache_estimates)
        , description(std::move(description))
        , verbosity(verbosity)
        , constraint_generators(std::move(constraint_generators))
        , use_integer_operator_counts(use_integer_operator_counts)
        , lp_solver(lp_solver)
    {
        downward::utils::validate_param_non_empty(
            "constraint_generators",
            this->constraint_generators);
    }

    unique_ptr<Evaluator> create_object(const SharedAbstractTask& task) override
    {
        auto transformation_result = transformation->transform(task);
        return std::make_unique<OperatorCountingHeuristic>(
            constraint_generators,
            use_integer_operator_counts,
            lp_solver,
            task,
            std::move(transformation_result),
            cache_estimates,
            description,
            verbosity);
    }
};

class OperatorCountingHeuristicFeature
    : public SharedTypedFeature<TaskDependentFactory<Evaluator>> {
public:
    OperatorCountingHeuristicFeature()
        : TypedFeature("operatorcounting")
    {
        document_title("Operator-counting heuristic");
        document_synopsis(
            "An operator-counting heuristic computes a linear program (LP) in "
            "each "
            "state. The LP has one variable Count_o for each operator o that "
            "represents how often the operator is used in a plan. Operator-"
            "counting constraints are linear constraints over these varaibles "
            "that "
            "are guaranteed to have a solution with Count_o = occurrences(o, "
            "pi) "
            "for every plan pi. Minimizing the total cost of operators subject "
            "to "
            "some operator-counting constraints is an admissible heuristic. "
            "For details, see" +
            format_conference_reference(
                {"Florian Pommerening",
                 "Gabriele Roeger",
                 "Malte Helmert",
                 "Blai Bonet"},
                "LP-based Heuristics for Cost-optimal Planning",
                "http://www.aaai.org/ocs/index.php/ICAPS/ICAPS14/paper/view/"
                "7892/8031",
                "Proceedings of the Twenty-Fourth International Conference"
                " on Automated Planning and Scheduling (ICAPS 2014)",
                "226-234",
                "AAAI Press",
                "2014"));

        add_list_option<shared_ptr<ConstraintGenerator>>(
            "constraint_generators",
            "methods that generate constraints over operator-counting "
            "variables");
        add_option<bool>(
            "use_integer_operator_counts",
            "restrict operator-counting variables to integer values. Computing "
            "the "
            "heuristic with integer variables can produce higher values but "
            "requires solving a MIP instead of an LP which is generally more "
            "computationally expensive. Turning this option on can thus "
            "drastically "
            "increase the runtime.",
            "false");
        add_lp_solver_option_to_feature(*this);
        add_heuristic_options_to_feature(*this, "operatorcounting");

        document_language_support("action costs", "supported");
        document_language_support(
            "conditional effects",
            "not supported (the heuristic supports them in theory, but none of "
            "the currently implemented constraint generators do)");
        document_language_support(
            "axioms",
            "not supported (the heuristic supports them in theory, but none of "
            "the currently implemented constraint generators do)");

        document_property("admissible", "yes");
        document_property(
            "consistent",
            "yes, if all constraint generators represent consistent "
            "heuristics");
        document_property("safe", "yes");
        // TODO: prefer operators that are non-zero in the solution.
        document_property("preferred operators", "no");
    }

    shared_ptr<TaskDependentFactory<Evaluator>>
    create_component(const Options& opts, const Context& context) const override
    {
        return make_shared_from_arg_tuples<OperatorCountingHeuristicFactory>(
            get_heuristic_arguments_from_options(context, opts),
            opts.get_list<shared_ptr<ConstraintGenerator>>(
                context,
                "constraint_generators"),
            opts.get<bool>(context, "use_integer_operator_counts"),
            get_lp_solver_arguments_from_options(context, opts));
    }
};
} // namespace

namespace downward::cli::heuristics {

void add_operator_counting_heuristic_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<OperatorCountingHeuristicFeature>();
}

} // namespace downward::cli::heuristics
