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
    [](LPSolverArgs lp_solver_args,
       double fp_epsilon,
       MDPSolverNoAlgorithmArgs mdp_solver_no_algorithm_args) {
        return make_shared_from_arg_tuples<MDPSolver>(
            make_shared_from_arg_tuples<IDualSolver>(
                std::move(lp_solver_args),
                fp_epsilon),
            std::move(mdp_solver_no_algorithm_args));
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
