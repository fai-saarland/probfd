#include "probfd_cli/solvers/i2dual.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/lp/lp_solver_options.h"

#include "probfd_cli/solvers/mdp_solver_options.h"

#include "probfd/solvers/mdp_solver.h"
#include "probfd/solvers/statistical_mdp_algorithm.h"

#include "probfd/algorithms/i2dual.h"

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
class I2DualSolver : public StatisticalMDPAlgorithmFactory {
    bool hpom_enabled_;
    bool incremental_hpom_updates_;
    lp::LPSolverType solver_type_;
    double fp_epsilon_;

public:
    I2DualSolver(
        bool disable_hpom,
        bool incremental_updates,
        lp::LPSolverType lp_solver,
        double fp_epsilon)
        : hpom_enabled_(!disable_hpom)
        , incremental_hpom_updates_(incremental_updates)
        , solver_type_(lp_solver)
        , fp_epsilon_(fp_epsilon)
    {
    }

    std::string get_algorithm_name() const override
    {
        return "i2dual";
    }

    std::unique_ptr<StatisticalMDPAlgorithm>
    create_algorithm(const SharedProbabilisticTask& task) override
    {
        return std::make_unique<AlgorithmAdaptor>(
            std::make_unique<algorithms::i2dual::I2Dual>(
                task,
                hpom_enabled_,
                incremental_hpom_updates_,
                solver_type_,
                fp_epsilon_));
    }
};

constexpr auto create_i2_dual_solver =
    [](bool disable_hpom,
       bool incremental_updates,
       downward::lp::LPSolverType lpsolver,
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
            std::make_shared<I2DualSolver>(
                disable_hpom,
                incremental_updates,
                lpsolver,
                fp_epsilon),
            std::move(state_space),
            std::move(heuristic),
            report_epsilon,
            report_enabled,
            std::move(policy_file),
            discard_policy,
            print_fact_names,
            verbosity);
    };

class I2DualSolverFeature
    : public SharedFunctionFeature<TaskSolverFactory, create_i2_dual_solver> {
public:
    I2DualSolverFeature()
        : FunctionFeature(
              "i2dual",
              Argument("disable_hpom", "", "false"),
              Argument("incremental_updates", "", "true"),
              get_lp_solver_argument(),
              Argument(
                  "fp_epsilon",
                  "The tolerance to use when checking for non-zero values in "
                  "an LP "
                  "solution.",
                  "0.0001"),
              get_base_solver_arguments_except_algorithm())
    {
        document_title("i^2-dual");

        document_lp_solver_notes(*this);
    }
};
} // namespace

namespace probfd::cli::solvers {

void add_i2dual_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<I2DualSolverFeature>(
        "probfd",
        "solvers");
}

} // namespace probfd::cli::solvers
