#include "probfd_cli/solvers/ta_topological_vi.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd_cli/solvers/mdp_solver_options.h"

#include "probfd/solvers/mdp_solver.h"
#include "probfd/solvers/statistical_mdp_algorithm.h"

#include "probfd/algorithms/ta_topological_value_iteration.h"

#include <memory>
#include <string>

using namespace downward;
using namespace probfd;
using namespace probfd::solvers;

using namespace probfd::cli::solvers;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class TATopologicalVISolver : public StatisticalMDPAlgorithmFactory {
    const value_t convergence_epsilon_;

public:
    explicit TATopologicalVISolver(value_t convergence_epsilon)
        : convergence_epsilon_(convergence_epsilon)
    {
    }

    std::string get_algorithm_name() const override
    {
        return "ta_topological_value_iteration";
    }

    std::unique_ptr<StatisticalMDPAlgorithm>
    create_algorithm(const SharedProbabilisticTask&) override
    {
        using TVIAlgorithm = algorithms::ta_topological_vi::
            TATopologicalValueIteration<State, OperatorID>;
        return std::make_unique<AlgorithmAdaptor>(
            std::make_unique<TVIAlgorithm>(convergence_epsilon_));
    }
};

constexpr auto create_ta_topological_vi_solver =
    [](std::shared_ptr<TaskStateSpaceFactory> state_space,
       std::shared_ptr<TaskHeuristicFactory> heuristic,
       std::optional<value_t> report_epsilon,
       bool report_enabled,
       std::string policy_file,
       bool discard_policy,
       bool print_fact_names,
       downward::utils::Verbosity verbosity,
       value_t convergence_epsilon) {
        return std::make_shared<MDPSolver>(
            std::make_shared<TATopologicalVISolver>(convergence_epsilon),
            std::move(state_space),
            std::move(heuristic),
            report_epsilon,
            report_enabled,
            std::move(policy_file),
            discard_policy,
            print_fact_names,
            verbosity);
    };

class TATopologicalVISolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_ta_topological_vi_solver> {
public:
    TATopologicalVISolverFeature()
        : FunctionFeature(
              "ta_topological_value_iteration",
              get_base_solver_arguments_except_algorithm(),
              Argument(
                  "convergence_epsilon",
                  "The tolerance for convergence checks.",
                  "10e-4"))
    {
        document_title("Trap-Aware Topological Value Iteration");
    }
};
} // namespace

namespace probfd::cli::solvers {

void add_ta_topological_value_iteration_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<TATopologicalVISolverFeature>(
        "probfd",
        "solvers");
}

} // namespace probfd::cli::solvers
