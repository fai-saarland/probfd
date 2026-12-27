#include "downward_cli/heuristics/single_potential_heuristics_feature.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/potentials/potential_options.h"

#include "downward/potentials/fact_potential_function.h"
#include "downward/potentials/potential_heuristic.h"
#include "downward/potentials/potential_optimizer.h"

#include "downward/utils/system.h"
#include "downward/utils/validation.h"

#include "downward/tasks/root_task.h"

#include "downward/initial_state_values.h"
#include "downward/task_dependent_factory.h"
#include "downward/task_transformation.h"

using namespace std;
using namespace downward;
using namespace downward::potentials;

using namespace downward::cli::potentials;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
enum class OptimizeFor {
    INITIAL_STATE,
    ALL_STATES,
};

FactPotentialFunction create_potential_function(
    const SharedAbstractTask& task,
    lp::LPSolverType lpsolver,
    double max_potential,
    OptimizeFor opt_func)
{
    PotentialOptimizer optimizer(task, lpsolver, max_potential);
    switch (opt_func) {
    case OptimizeFor::INITIAL_STATE: {
        const State& initial_state = get_init(task).get_initial_state();
        return optimizer.optimize_for_state(initial_state);
    }
    case OptimizeFor::ALL_STATES: {
        return optimizer.optimize_for_all_states();
    }
    default: {
        throw utils::CriticalError("Unknown optimization function");
    }
    }
}

class PotentialHeuristicFactory : public TaskDependentFactory<Evaluator> {
    std::shared_ptr<TaskTransformation> transformation;
    bool cache_estimates;
    std::string description;
    utils::Verbosity verbosity;
    double max_potential;
    lp::LPSolverType lp_solver;
    OptimizeFor mode;

public:
    PotentialHeuristicFactory(
        double max_potential,
        lp::LPSolverType lp_solver,
        shared_ptr<TaskTransformation> transformation,
        bool cache_estimates,
        string description,
        utils::Verbosity verbosity,
        OptimizeFor mode)
        : transformation(std::move(transformation))
        , cache_estimates(cache_estimates)
        , description(std::move(description))
        , verbosity(verbosity)
        , max_potential(max_potential)
        , lp_solver(lp_solver)
        , mode(mode)
    {
        utils::validate_param_non_negative("max_potential", max_potential);
    }

    unique_ptr<Evaluator> create_object(const SharedAbstractTask& task) override
    {
        auto transformation_result = transformation->transform(task);

        auto function = create_potential_function(
            transformation_result.transformed_task,
            lp_solver,
            max_potential,
            mode);

        return std::make_unique<PotentialHeuristic>(
            description,
            verbosity,
            task,
            std::move(transformation_result),
            cache_estimates,
            std::move(function));
    }
};

constexpr auto create_initial_state_potential_heuristic =
    [](double max_potential,
       lp::LPSolverType lpsolver,
       shared_ptr<TaskTransformation> transform,
       bool cache_estimates,
       string description,
       utils::Verbosity verbosity) {
        return make_shared<PotentialHeuristicFactory>(
            max_potential,
            lpsolver,
            std::move(transform),
            cache_estimates,
            std::move(description),
            verbosity,
            OptimizeFor::INITIAL_STATE);
    };

class InitialStatePotentialHeuristicFeature
    : public SharedFunctionFeature<
          TaskDependentFactory<Evaluator>,
          create_initial_state_potential_heuristic> {
public:
    InitialStatePotentialHeuristicFeature()
        : FunctionFeature(
              "initial_state_potential_heuristic",
              get_admissible_potentials_arguments("initial_state_potential"))
    {
        document_subcategory("heuristics_potentials");
        document_title("Potential heuristic optimized for initial state");
        document_synopsis(get_admissible_potentials_reference());

        document_admissible_potentials_notes(*this);
    }
};

constexpr auto create_all_states_potential_heuristic =
    [](double max_potential,
       lp::LPSolverType lpsolver,
       shared_ptr<TaskTransformation> transform,
       bool cache_estimates,
       string description,
       utils::Verbosity verbosity) {
        return make_shared<PotentialHeuristicFactory>(
            max_potential,
            lpsolver,
            std::move(transform),
            cache_estimates,
            std::move(description),
            verbosity,
            OptimizeFor::ALL_STATES);
    };

class AllStatesPotentialHeuristicFeature
    : public SharedFunctionFeature<
          TaskDependentFactory<Evaluator>,
          create_all_states_potential_heuristic> {
public:
    AllStatesPotentialHeuristicFeature()
        : FunctionFeature(
              "all_states_potential_heuristic",
              get_admissible_potentials_arguments("all_states_potential"))
    {
        document_subcategory("heuristics_potentials");
        document_title("Potential heuristic optimized for all states");
        document_synopsis(get_admissible_potentials_reference());

        document_admissible_potentials_notes(*this);
    }
};
} // namespace

namespace downward::cli::heuristics {

void add_single_potential_heuristics_features(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<InitialStatePotentialHeuristicFeature>(
        "downward",
        "heuristics");
    raw_registry.insert_feature_plugin<AllStatesPotentialHeuristicFeature>(
        "downward",
        "heuristics");
}

} // namespace downward::cli::heuristics
