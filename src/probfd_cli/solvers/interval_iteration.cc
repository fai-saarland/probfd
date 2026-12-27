#include "probfd_cli/solvers/interval_iteration.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd_cli/solvers/mdp_solver_options.h"

#include "probfd/solvers/mdp_solver.h"
#include "probfd/solvers/statistical_mdp_algorithm.h"

#include "probfd/algorithms/interval_iteration.h"

#include "downward/operator_id.h"
#include "downward/state.h"

#include <memory>
#include <string>

using namespace downward;
using namespace utils;

using namespace probfd;
using namespace probfd::solvers;
using namespace probfd::algorithms::interval_iteration;

using namespace probfd::cli::solvers;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class IntervalIterationSolver : public StatisticalMDPAlgorithmFactory {
    const value_t convergence_epsilon_;

public:
    explicit IntervalIterationSolver(value_t convergence_epsilon)
        : convergence_epsilon_(convergence_epsilon)
    {
    }

    std::string get_algorithm_name() const override
    {
        return "interval_iteration";
    }

    std::unique_ptr<StatisticalMDPAlgorithm>
    create_algorithm(const SharedProbabilisticTask&) override
    {
        return std::make_unique<AlgorithmAdaptor>(
            std::make_unique<IntervalIteration<State, OperatorID>>(
                convergence_epsilon_,
                false,
                false));
    }
};

constexpr auto create_interval_iteration_solver =
    [](MDPSolverNoAlgorithmArgs mdp_solver_no_algorithm_args,
       value_t convergence_epsilon) {
        return make_shared_from_arg_tuples<MDPSolver>(
            make_shared_from_arg_tuples<IntervalIterationSolver>(
                convergence_epsilon),
            std::move(mdp_solver_no_algorithm_args));
    };

class IntervalIterationSolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_interval_iteration_solver> {
public:
    IntervalIterationSolverFeature()
        : FunctionFeature(
              "interval_iteration",
              get_base_solver_arguments_except_algorithm(),
              Argument(
                  "convergence_epsilon",
                  "The tolerance for convergence checks.",
                  "10e-4"))
    {
        document_title("Interval Iteration");
    }
};
} // namespace

namespace probfd::cli::solvers {

void add_interval_iteration_solver_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<IntervalIterationSolverFeature>(
        "probfd",
        "solvers");
}

} // namespace probfd::cli::solvers
