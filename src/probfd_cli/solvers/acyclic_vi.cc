#include "probfd_cli/solvers/acyclic_vi.h"

#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd_cli/solvers/mdp_solver_options.h"

#include "probfd/solvers/mdp_solver.h"
#include "probfd/solvers/statistical_mdp_algorithm.h"

#include "probfd/algorithms/acyclic_value_iteration.h"

#include "downward/operator_id.h"
#include "downward/state.h"

#include <memory>
#include <string>

using namespace downward;
using namespace utils;

using namespace probfd;
using namespace probfd::solvers;
using namespace probfd::algorithms;
using namespace probfd::algorithms::acyclic_vi;

using namespace probfd::cli::solvers;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class AcyclicVIWithStatistics : public StatisticalMDPAlgorithm {
    AcyclicValueIteration<State, OperatorID> algorithm;

    unsigned long long state_expansions = 0;
    unsigned long long goal_states = 0;
    unsigned long long terminal_states = 0;
    unsigned long long pruned_states = 0;

public:
    AcyclicVIWithStatistics()
    {
        algorithm.registerObserverForSupported(*this);
    }

    std::unique_ptr<PolicyType> compute_policy(
        MDPType& mdp,
        HeuristicType& heuristic,
        ParamType<State> state,
        ProgressReport progress,
        FSeconds max_time) override
    {
        return algorithm
            .compute_policy(mdp, heuristic, state, progress, max_time);
    }

    void handleEvent(const StateExpansion&)
    {
        ++state_expansions;
    }

    void handleEvent(const GoalStateExpansion&)
    {
        ++goal_states;
    }

    void handleEvent(const TerminalStateExpansion&)
    {
        ++terminal_states;
    }

    void handleEvent(const PruneStateExpansion&)
    {
        ++pruned_states;
    }

    void print_statistics(std::ostream& out) const override
    {
        std::println(out, "  Expanded state(s): {}", state_expansions);
        std::println(out, "  Pruned state(s): {}", pruned_states);
        std::println(out, "  Terminal state(s): {}", terminal_states);
        std::println(out, "  Goal state(s): {}", goal_states);
    }
};

class AcyclicVISolver : public StatisticalMDPAlgorithmFactory {
public:
    std::string get_algorithm_name() const override
    {
        return "acyclic_value_iteration";
    }

    std::unique_ptr<StatisticalMDPAlgorithm>
    create_algorithm(const SharedProbabilisticTask&) override
    {
        return std::make_unique<AcyclicVIWithStatistics>();
    }
};

constexpr auto create_acyclic_vi_solver =
    [](MDPSolverNoAlgorithmArgs mdp_solver_no_algorithm_args) {
        return make_shared_from_arg_tuples<MDPSolver>(
            std::make_shared<AcyclicVISolver>(),
            std::move(mdp_solver_no_algorithm_args));
    };

class AcyclicVISolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_acyclic_vi_solver> {
public:
    AcyclicVISolverFeature()
        : FunctionFeature(
              "acyclic_value_iteration",
              get_base_solver_arguments_except_algorithm())
    {
        document_title("Acyclic Value Iteration");
    }
};
} // namespace

namespace probfd::cli::solvers {

void add_acyclic_value_iteration_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<AcyclicVISolverFeature>(
        "probfd",
        "solvers");
}

} // namespace probfd::cli::solvers
