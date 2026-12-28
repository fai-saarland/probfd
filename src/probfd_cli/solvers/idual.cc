#include "probfd_cli/solvers/idual.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/lp/lp_solver_options.h"

#include "probfd_cli/solvers/mdp_solver_options.h"

#include "probfd/solvers/mdp_solver.h"
#include "probfd/solvers/statistical_mdp_algorithm.h"

#include "probfd/algorithms/idual.h"

#include "downward/lp/lp_solver.h"

#include "downward/operator_id.h"
#include "downward/state.h"

#include <memory>
#include <string>

using namespace downward;
using namespace probfd;
using namespace probfd::algorithms;
using namespace probfd::solvers;

using namespace probfd::cli::solvers;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::lp::document_lp_solver_notes;
using downward::cli::lp::get_lp_solver_argument;
using downward::cli::lp::LPSolverArgs;

namespace {
class IDualSolver : public StatisticalMDPAlgorithmFactory {
    const lp::LPSolverType solver_type_;
    const double fp_epsilon_;

public:
    IDualSolver(lp::LPSolverType lp_solver_type, double fp_epsilon)
        : solver_type_(lp_solver_type)
        , fp_epsilon_(fp_epsilon)
    {
    }

    std::string get_algorithm_name() const override
    {
        return "idual";
    }

    std::unique_ptr<StatisticalMDPAlgorithm>
    create_algorithm(const SharedProbabilisticTask&) override
    {
        using IDualAlgorithm = algorithms::idual::IDual<State, OperatorID>;

        return std::make_unique<AlgorithmAdaptor>(
            std::make_unique<IDualAlgorithm>(solver_type_, fp_epsilon_));
    }
};

constexpr auto create_i_dual_solver =
    [](downward::lp::LPSolverType lpsolver,
       double fp_epsilon,
       std::shared_ptr<TaskStateSpaceFactory> state_space,
       std::shared_ptr<TaskHeuristicFactory> heuristic,
       std::optional<value_t> report_epsilon,
       bool report_enabled,
       std::string policy_file,
       bool discard_policy,
       bool print_fact_names,
       downward::utils::Verbosity verbosity) {
        return std::make_shared<MDPSolver>(
            std::make_shared<IDualSolver>(lpsolver, fp_epsilon),
            std::move(state_space),
            std::move(heuristic),
            report_epsilon,
            report_enabled,
            std::move(policy_file),
            discard_policy,
            print_fact_names,
            verbosity);
    };

class IDualSolverFeature
    : public SharedFunctionFeature<TaskSolverFactory, create_i_dual_solver> {
public:
    IDualSolverFeature()
        : FunctionFeature(
              "idual",
              get_lp_solver_argument(),
              Argument(
                  "fp_epsilon",
                  "The tolerance to use when checking for non-zero values in "
                  "an LP "
                  "solution.",
                  "0.0001"),
              get_base_solver_arguments_except_algorithm())
    {
        document_title("i-dual");

        document_lp_solver_notes(*this);
    }
};
} // namespace

namespace probfd::cli::solvers {

void add_idual_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<IDualSolverFeature>("probfd", "solvers");
}

} // namespace probfd::cli::solvers
