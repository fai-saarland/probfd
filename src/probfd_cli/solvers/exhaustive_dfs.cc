#include "probfd_cli/solvers/exhaustive_dfs.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd_cli/solvers/mdp_solver_options.h"

#include "probfd/solvers/mdp_solver.h"
#include "probfd/solvers/statistical_mdp_algorithm.h"

#include "probfd/algorithms/exhaustive_dfs.h"
#include "probfd/algorithms/fdr_types.h"
#include "probfd/algorithms/transition_sorter.h"

#include "probfd/probabilistic_task.h"

#include "downward/operator_id.h"
#include "downward/state.h"
#include "probfd/termination_costs.h"

#include <memory>
#include <string>

using namespace downward;
using namespace probfd;
using namespace probfd::algorithms;
using namespace probfd::algorithms::exhaustive_dfs;
using namespace probfd::solvers;

using namespace probfd::cli::solvers;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class ExhaustiveDFSSolver : public StatisticalMDPAlgorithmFactory {
    const value_t convergence_epsilon_;

    const std::shared_ptr<FDRTransitionSorter> transition_sort_;

    const bool dual_bounds_;
    const bool path_updates_;
    const bool only_propagate_when_changed_;

public:
    ExhaustiveDFSSolver(
        value_t convergence_epsilon,
        std::shared_ptr<FDRTransitionSorter> order,
        bool dual_bounds,
        bool reverse_path_updates,
        bool only_propagate_when_changed)
        : convergence_epsilon_(convergence_epsilon)
        , transition_sort_(std::move(order))
        , dual_bounds_(dual_bounds)
        , path_updates_(reverse_path_updates)
        , only_propagate_when_changed_(only_propagate_when_changed)
    {
    }

    std::string get_algorithm_name() const override
    {
        return "exhaustive_dfs";
    }

    std::unique_ptr<StatisticalMDPAlgorithm>
    create_algorithm(const SharedProbabilisticTask& task) override
    {
        using Algorithm = ExhaustiveDepthFirstSearch<State, OperatorID, false>;
        using Algorithm2 = ExhaustiveDepthFirstSearch<State, OperatorID, true>;

        const auto& term_costs = get_shared_termination_costs(task);

        Interval cost_bound(0_vt, term_costs->get_non_goal_termination_cost());

        if (dual_bounds_) {
            return std::make_unique<AlgorithmAdaptor>(
                std::make_unique<Algorithm2>(
                    convergence_epsilon_,
                    transition_sort_,
                    cost_bound,
                    path_updates_,
                    only_propagate_when_changed_));
        } else {
            return std::make_unique<AlgorithmAdaptor>(
                std::make_unique<Algorithm>(
                    convergence_epsilon_,
                    transition_sort_,
                    cost_bound,
                    path_updates_,
                    only_propagate_when_changed_));
        }
    }
};

constexpr auto create_exhaustive_dfs_solver =
    [](value_t convergence_epsilon,
       std::optional<std::shared_ptr<FDRTransitionSorter>> order,
       bool dual_bounds,
       bool reverse_path_updates,
       bool only_propagate_when_changed,
       std::shared_ptr<TaskStateSpaceFactory> state_space,
       std::shared_ptr<TaskHeuristicFactory> heuristic,
       std::optional<value_t> report_epsilon,
       bool report_enabled,
       std::string policy_file,
       bool discard_policy,
       bool print_fact_names,
       downward::utils::Verbosity verbosity) {
        return std::make_shared<MDPSolver>(
            std::make_shared<ExhaustiveDFSSolver>(
                convergence_epsilon,
                order.value_or(nullptr),
                dual_bounds,
                reverse_path_updates,
                only_propagate_when_changed),
            std::move(state_space),
            std::move(heuristic),
            report_epsilon,
            report_enabled,
            std::move(policy_file),
            discard_policy,
            print_fact_names,
            verbosity);
    };

class ExhaustiveDFSSolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_exhaustive_dfs_solver> {
public:
    ExhaustiveDFSSolverFeature()
        : FunctionFeature(
              "exhaustive_dfs",
              Argument(
                  "convergence_epsilon",
                  "The tolerance for convergence checks.",
                  "10e-4"),
              Argument("order", ""),
              Argument("dual_bounds", "", "false"),
              Argument("reverse_path_updates", "", "true"),
              Argument("only_propagate_when_changed", "", "true"),
              get_base_solver_arguments_except_algorithm())
    {
        document_title("Exhaustive Depth-First Search");
    }
};
} // namespace

namespace probfd::cli::solvers {

void add_exhaustive_dfs_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<ExhaustiveDFSSolverFeature>(
        "probfd",
        "solvers");
}

} // namespace probfd::cli::solvers
