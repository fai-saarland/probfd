#include "probfd_cli/solvers/bisimulation_vi.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd/solver_interface.h"

#include "probfd/bisimulation/bisimilar_state_space.h"

#include "probfd/algorithms/interval_iteration.h"
#include "probfd/algorithms/topological_value_iteration.h"

#include "probfd/heuristics/blind_heuristic.h"

#include "probfd/tasks/root_task.h"

#include "probfd/progress_report.h"

#include "probfd/task_termination_cost_function.h"
#include "probfd/termination_cost_function.h"

#include "probfd/tasks/determinization_task.h"

#include "probfd/utils/timed.h"

#include "downward/merge_and_shrink/factored_transition_system.h"
#include "downward/merge_and_shrink/merge_and_shrink_representation.h"
#include "downward/merge_and_shrink/transition_system.h"

#include "downward/task_utils/task_properties.h"

#include "downward/utils/system.h"
#include "downward/utils/timer.h"

#include "downward/initial_state_values.h"

#include <iostream>
#include <memory>
#include <string>

using namespace downward;
using namespace probfd;
using namespace probfd::bisimulation;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
void print_bisimulation_stats(
    std::ostream& out,
    utils::FSeconds time,
    unsigned states,
    unsigned transitions)
{
    std::println(out, "  Bisimulation time: {}", time);
    std::println(out, "  Bisimilar states: {}", states);
    std::println(out, "  Transitions in bisimulation: {}", transitions);
}

class BisimulationSolver : public SolverInterface {
    using QState = bisimulation::QuotientState;
    using QAction = OperatorID;

    SharedProbabilisticTask task;
    std::unique_ptr<MDPAlgorithm<QState, QAction>> solver;
    std::string algorithm_name;

public:
    BisimulationSolver(
        SharedProbabilisticTask task,
        std::unique_ptr<MDPAlgorithm<QState, QAction>> solver,
        std::string algorithm_name)
        : task(std::move(task))
        , solver(std::move(solver))
        , algorithm_name(std::move(algorithm_name))
    {
    }

    bool solve(downward::utils::FSeconds max_time) override
    {
        auto determinization = tasks::create_determinization_task(task);

        std::print(
            std::cout,
            "Computing all-outcomes determinization bisimulation... ");
        auto [transition_system, state_mapping, distances] = run_log_time(
            std::cout,
            bisimulation::compute_bisimulation_on_determinization,
            to_refs(determinization));

        const auto& init_vals = get_init(task);
        const auto& operators = get_operators(task);
        const auto& goals = get_goal(task);
        const auto& cost_function = get_cost_function(task);
        const auto& term_costs = get_termination_costs(task);

        State initial = init_vals.get_initial_state();
        initial.unpack();

        if (!transition_system->is_solvable(*distances)) {
            std::cout << "Initial state recognized as unsolvable!" << std::endl;
            const auto cost = term_costs.get_non_goal_termination_cost();
            print_analysis_result(Interval(cost));
            std::cout << std::endl;
            return false;
        }

        std::print(
            std::cout,
            "Constructing bisimulation abstract state space... ");
        auto [state_space, state_space_time] =
            run_log_time_r(std::cout, [&](const utils::Timer&) {
                return bisimulation::BisimilarStateSpace(
                    task,
                    *transition_system);
            });

        unsigned states = state_space.num_bisimilar_states();
        unsigned transitions = state_space.num_transitions();

        std::cout << "Bisimilar state space contains " << states
                  << " states and " << transitions << " transitions."
                  << std::endl;

        const auto initial_state =
            static_cast<QuotientState>(state_mapping->get_value(initial));

        std::print(
            std::cout,
            "Running {} on the bisimulation...",
            algorithm_name);
        auto [policy, vi_time] =
            run_log_time_r(std::cout, [&](const utils::Timer& vi_timer) {
                heuristics::BlindHeuristic<QState> blind(
                    operators,
                    cost_function,
                    term_costs);

                ProgressReport progress;
                progress.register_print([&](std::ostream& out) {
                    std::print(
                        out,
                        "memory={}",
                        utils::get_peak_memory_in_kib());
                });

                progress.register_print([&](std::ostream& out) {
                    std::print(out, "t={}", vi_timer());
                });

                return solver->compute_policy(
                    state_space,
                    blind,
                    initial_state,
                    progress,
                    max_time);
            });

        std::cout << std::endl;

        auto d = policy->get_decision(initial_state);

        const Interval val =
            d.has_value()
                ? d->q_value_interval
                : Interval(
                      downward::task_properties::is_goal_state(goals, initial)
                          ? term_costs.get_goal_termination_cost()
                          : term_costs.get_non_goal_termination_cost());

        print_analysis_result(val);

        std::cout << std::endl;
        std::cout << "Bisimulation:" << std::endl;
        print_bisimulation_stats(
            std::cout,
            state_space_time,
            states,
            transitions);

        std::cout << std::endl;
        std::cout << "Algorithm " << algorithm_name
                  << " statistics:" << std::endl;
        std::cout << "  Actual solver time: " << vi_time << std::endl;
        solver->print_statistics(std::cout);

        return true;
    }
};

class BisimulationIterationFactory : public TaskSolverFactory {
    using QState = bisimulation::QuotientState;
    using QAction = OperatorID;

    const bool convergence_epsilon_;
    const bool interval_iteration_;

public:
    BisimulationIterationFactory(bool convergence_epsilon, bool interval)
        : convergence_epsilon_(convergence_epsilon)
        , interval_iteration_(interval)
    {
    }

    std::string get_algorithm_name() const
    {
        return (
            interval_iteration_ ? "bisimulation interval iteration"
                                : "bisimulation value iteration");
    }

    std::unique_ptr<SolverInterface>
    create(const SharedProbabilisticTask& task) override
    {
        using namespace algorithms::interval_iteration;
        using namespace algorithms::topological_vi;

        std::unique_ptr<MDPAlgorithm<QState, QAction>> solver;

        if (interval_iteration_) {
            solver = std::make_unique<IntervalIteration<QState, QAction>>(
                convergence_epsilon_,
                false,
                true);
        } else {
            solver =
                std::make_unique<TopologicalValueIteration<QState, QAction>>(
                    convergence_epsilon_,
                    true);
        }

        return std::make_unique<BisimulationSolver>(
            task,
            std::move(solver),
            get_algorithm_name());
    }
};

constexpr auto create_bisimulation_vi_solver = [](value_t convergence_epsilon) {
    return std::make_shared<BisimulationIterationFactory>(
        convergence_epsilon,
        false);
};

class BisimulationVISolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_bisimulation_vi_solver> {
public:
    BisimulationVISolverFeature()
        : FunctionFeature(
              "bisimulation_vi",
              Argument(
                  "convergence_epsilon",
                  "The tolerance for convergence checks.",
                  "10e-4"))
    {
        document_title("Bisimulation Value Iteration");
    }
};

constexpr auto create_bisimulation_ii_solver = [](value_t convergence_epsilon) {
    return std::make_shared<BisimulationIterationFactory>(
        convergence_epsilon,
        true);
};

class BisimulationIISolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_bisimulation_ii_solver> {
public:
    BisimulationIISolverFeature()
        : FunctionFeature(
              "bisimulation_ii",
              Argument(
                  "convergence_epsilon",
                  "The tolerance for convergence checks.",
                  "10e-4"))
    {
        document_title("Bisimulation Interval Iteration");
    }
};
} // namespace

namespace probfd::cli::solvers {

void add_bisimulation_value_iteration_features(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<BisimulationVISolverFeature>(
        "probfd",
        "solvers");
    raw_registry.insert_feature_plugin<BisimulationIISolverFeature>(
        "probfd",
        "solvers");
}

} // namespace probfd::cli::solvers
