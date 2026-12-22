#include "probfd/solvers/mdp_solver.h"

#include "probfd/solvers/statistical_mdp_algorithm.h"

#include "probfd/caching_task_state_space.h"
#include "probfd/heuristic.h"
#include "probfd/labelled_successor_pmf.h"
#include "probfd/mdp_algorithm.h"
#include "probfd/policy.h"
#include "probfd/probabilistic_operator_space.h"
#include "probfd/probabilistic_task.h"
#include "probfd/task_action_cost_function.h"
#include "probfd/task_heuristic_factory.h"
#include "probfd/task_state_space_factory.h"
#include "probfd/task_termination_cost_function.h"

#include "probfd/utils/timed.h"

#include "downward/utils/exceptions.h"
#include "downward/utils/system.h"
#include "downward/utils/timer.h"

#include <deque>
#include <fstream>
#include <iostream>
#include <limits>
#include <optional>

using namespace downward;
using namespace downward::utils;

namespace probfd::solvers {

namespace {
void print_policy(
    std::ostream& out,
    const std::function<std::string(const State&)>& state_fmt,
    const std::function<std::string(const OperatorID&)>& action_fmt,
    const Policy<State, OperatorID>& policy,
    MDP<State, OperatorID>& mdp,
    const State& initial_state)
{
    const StateID initial_state_id = mdp.get_state_id(initial_state);

    std::deque<StateID> queue;
    std::set<StateID> visited;
    queue.push_back(initial_state_id);
    visited.insert(initial_state_id);

    do {
        const StateID state_id = queue.front();
        queue.pop_front();

        const State state = mdp.get_state(state_id);

        const auto decision = policy.get_decision(state);

        if (!decision) {
            continue;
        }

        println(
            out,
            "{} -> {}\n",
            state_fmt(state),
            action_fmt(decision->action));

        SuccessorPMF successor_pmf;
        mdp.generate_action_transitions(
            state,
            decision->action,
            successor_pmf);

        for (const probfd::StateID succ_id :
             successor_pmf.non_source_successor_pmf.support()) {
            if (visited.insert(succ_id).second) {
                queue.push_back(succ_id);
            }
        }
    } while (!queue.empty());
}
} // namespace

MDPSolver::MDPSolver(
    std::shared_ptr<StatisticalMDPAlgorithmFactory> algorithm_factory,
    std::shared_ptr<TaskStateSpaceFactory> task_state_space_factory,
    std::shared_ptr<TaskHeuristicFactory> heuristic_factory,
    std::optional<value_t> report_epsilon,
    bool report_enabled,
    std::string policy_filename,
    bool discard_policy,
    bool print_fact_names,
    Verbosity verbosity)
    : algorithm_factory_(std::move(algorithm_factory))
    , task_state_space_factory_(std::move(task_state_space_factory))
    , heuristic_factory_(std::move(heuristic_factory))
    , log_(get_log_for_verbosity(verbosity))
    , policy_filename(
          discard_policy ? std::nullopt
                         : std::optional(std::move(policy_filename)))
    , print_fact_names(print_fact_names)
    , report_epsilon(report_epsilon)
    , report_enabled(report_enabled)
{
}

MDPSolver::~MDPSolver() = default;

namespace {
class Solver : public SolverInterface {
    SharedProbabilisticTask task;

    std::unique_ptr<StatisticalMDPAlgorithm> algorithm;
    std::unique_ptr<TaskStateSpace> state_space;
    std::unique_ptr<FDRHeuristic> heuristic;
    std::string algorithm_name;
    std::optional<std::string> policy_filename;
    bool print_fact_names;

    ProgressReport progress;

    static constexpr int precision = 3;

public:
    Solver(
        SharedProbabilisticTask task,
        std::unique_ptr<StatisticalMDPAlgorithm> algorithm,
        std::unique_ptr<TaskStateSpace> state_space,
        std::unique_ptr<FDRHeuristic> heuristic,
        std::string algorithm_name,
        std::optional<std::string> policy_filename,
        bool print_fact_names,
        std::optional<value_t> report_epsilon,
        bool report_enabled)
        : task(std::move(task))
        , algorithm(std::move(algorithm))
        , state_space(std::move(state_space))
        , heuristic(std::move(heuristic))
        , algorithm_name(std::move(algorithm_name))
        , policy_filename(std::move(policy_filename))
        , print_fact_names(print_fact_names)
        , progress(report_epsilon, std::cout, report_enabled)
    {
    }

    bool solve(FSeconds max_time) override
    {
        print(std::cout, "Running MDP algorithm {}", algorithm_name);

        if (max_time != FSeconds::max()) {
            println(
                std::cout,
                " with a time limit of {:.{}f} seconds.",
                max_time.count(),
                precision);
        }

        println(std::cout, " without a time limit.");

        try {
            Timer total_timer;

            const State& initial_state = state_space->get_initial_state();

            TaskActionCostFunction action_cost_function(
                get_shared_cost_function(task));

            TaskTerminationCostFunction term_cost_function(
                get_shared_goal(task),
                get_shared_termination_costs(task));

            CompositeMDP mdp{*state_space,
                             action_cost_function,
                             term_cost_function};

            const Timer search_timer;

            progress.register_print([&](std::ostream& out) {
                std::print(
                    out,
                    "t={:.{}f}s",
                    search_timer().count(),
                    precision);
            });

            progress.register_print([&](std::ostream& out) {
                std::print(out, "memory={}", get_peak_memory_in_kib());
            });

            const std::unique_ptr<Policy<State, OperatorID>> policy =
                algorithm->compute_policy(
                    mdp,
                    *heuristic,
                    initial_state,
                    progress,
                    max_time);

            total_timer.stop();

            println(
                std::cout,
                "Finished after {:.{}f} seconds.\n",
                total_timer().count(),
                precision);

            if (policy) {
                using namespace std;

                Interval value;

                if (const auto d = policy->get_decision(initial_state)) {
                    value = d->q_value_interval;
                } else {
                    value = Interval(INFINITE_VALUE);
                }

                print_analysis_result(value);

                const auto& variables = get_variables(task);
                const auto& operators = get_operators(task);

                if (policy_filename) {
                    std::ofstream out(*policy_filename);
                    auto print_state = [this, &variables](const State& state) {
                        const auto fact_set = as_fact_pair_set(state);

                        if (print_fact_names) {
                            auto get_fact_name = std::bind_front(
                                &VariableSpace::get_fact_name,
                                std::ref(variables));
                            return std::format(
                                "{:n}",
                                fact_set |
                                    std::views::transform(get_fact_name));
                        } else {
                            return std::format("{::a}", fact_set);
                        }
                    };

                    auto print_action = [&operators](const OperatorID& op_id) {
                        return operators.get_operator_name(op_id.get_index());
                    };

                    print_policy(
                        out,
                        print_state,
                        print_action,
                        *policy,
                        mdp,
                        initial_state);
                }
            }

            println(std::cout, "\nState space interface statistics:");
            state_space->print_statistics(std::cout);

            println(std::cout, "\nAlgorithm {} statistics:", algorithm_name);
            println(
                std::cout,
                "  Actual solver time: {:.{}}",
                total_timer(),
                precision);
            algorithm->print_statistics(std::cout);
            heuristic->print_statistics();

            return policy != nullptr;
        } catch (const TimeoutException&) {
            println(std::cout, "Time limit reached. Analysis was aborted.");
        }

        return false;
    }
};
} // namespace

std::unique_ptr<SolverInterface>
MDPSolver::create(const SharedProbabilisticTask& task)
{
    std::print(std::cout, "Constructing MDP algorithm... ");
    std::unique_ptr algorithm = run_log_time(
        std::cout,
        &StatisticalMDPAlgorithmFactory::create_algorithm,
        *algorithm_factory_,
        task);

    std::print(std::cout, "Constructing task state space generator... ");
    std::unique_ptr state_space = run_log_time(
        std::cout,
        &TaskStateSpaceFactory::create_object,
        *task_state_space_factory_,
        task);

    std::print(std::cout, "Constructing heuristic... ");
    std::unique_ptr heuristic = run_log_time(
        std::cout,
        &TaskHeuristicFactory::create_object,
        *heuristic_factory_,
        task);

    return std::make_unique<Solver>(
        task,
        std::move(algorithm),
        std::move(state_space),
        std::move(heuristic),
        algorithm_factory_->get_algorithm_name(),
        policy_filename,
        print_fact_names,
        report_epsilon,
        report_enabled);
}

} // namespace probfd::solvers
