#include "probfd_cli/solvers/topological_vi.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd_cli/solvers/mdp_solver_options.h"

#include "probfd/solvers/mdp_solver.h"
#include "probfd/solvers/statistical_mdp_algorithm.h"

#include "probfd/algorithms/topological_value_iteration.h"

#include "downward/operator_id.h"
#include "downward/state.h"

#include <memory>
#include <string>

using namespace downward;
using namespace utils;

using namespace probfd;
using namespace probfd::solvers;
using namespace probfd::algorithms::topological_vi;

using namespace probfd::cli::solvers;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class TopologicalVISolver : public StatisticalMDPAlgorithmFactory {
    const value_t convergence_epsilon_;

public:
    explicit TopologicalVISolver(value_t convergence_epsilon)
        : convergence_epsilon_(convergence_epsilon)
    {
    }

    std::string get_algorithm_name() const override
    {
        return "topological_value_iteration";
    }

    std::unique_ptr<StatisticalMDPAlgorithm>
    create_algorithm(const SharedProbabilisticTask&) override
    {
        return std::make_unique<AlgorithmAdaptor>(
            std::make_unique<TopologicalValueIteration<State, OperatorID>>(
                convergence_epsilon_,
                true));
    }
};

constexpr auto create_topological_vi_solver =
    [](MDPSolverNoAlgorithmArgs mdp_solver_no_algorithm_args,
       value_t convergence_epsilon) {
        return make_shared_from_arg_tuples<MDPSolver>(
            make_shared_from_arg_tuples<TopologicalVISolver>(
                convergence_epsilon),
            std::move(mdp_solver_no_algorithm_args));
    };

class TopologicalVISolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_topological_vi_solver> {
public:
    TopologicalVISolverFeature()
        : FunctionFeature(
              "topological_value_iteration",
              get_base_solver_arguments_except_algorithm(),
              Argument(
                  "convergence_epsilon",
                  "The tolerance for convergence checks.",
                  "10e-4"))
    {
        document_title("Topological Value Iteration");
    }
};
} // namespace

namespace probfd::cli::solvers {

void add_topological_value_iteration_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<TopologicalVISolverFeature>(
        "probfd",
        "solvers");
}

} // namespace probfd::cli::solvers
