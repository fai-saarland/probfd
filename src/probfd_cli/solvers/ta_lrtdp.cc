#include "probfd_cli/solvers/ta_lrtdp.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd_cli/naming_conventions.h"

#include "probfd_cli/solvers/mdp_heuristic_search_options.h"
#include "probfd_cli/solvers/mdp_solver_options.h"

#include "probfd/algorithms/successor_sampler.h"
#include "probfd/algorithms/trap_aware_lrtdp.h"
#include "probfd/solvers/mdp_heuristic_search.h"

#include <memory>
#include <string>

using namespace downward;
using namespace utils;

using namespace probfd;
using namespace probfd::solvers;
using namespace probfd::algorithms;
using namespace probfd::algorithms::trap_aware_lrtdp;

using namespace probfd::cli;
using namespace probfd::cli::solvers;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
using QSuccessorSampler =
    SuccessorSampler<quotients::QuotientAction<OperatorID>>;

class TrapAwareLRTDPSolver : public MDPHeuristicSearchBase<false, true> {
    const std::shared_ptr<QSuccessorSampler> successor_sampler_;
    const TrialTerminationCondition stop_consistent_;
    const bool reexpand_traps_;

public:
    TrapAwareLRTDPSolver(
        value_t convergence_epsilon,
        bool dual_bounds,
        std::shared_ptr<PolicyPickerType<false, true>> policy,
        std::shared_ptr<QSuccessorSampler> successor_sampler,
        TrialTerminationCondition terminate_trial,
        bool reexpand_traps)
        : MDPHeuristicSearchBase<false, true>(
              convergence_epsilon,
              dual_bounds,
              std::move(policy))
        , successor_sampler_(std::move(successor_sampler))
        , stop_consistent_(terminate_trial)
        , reexpand_traps_(reexpand_traps)
    {
    }

    std::string get_algorithm_name() const override
    {
        return "talrtdp";
    }

    std::string get_heuristic_search_name() const override
    {
        return "";
    }

    std::unique_ptr<StatisticalMDPAlgorithm>
    create_algorithm(const SharedProbabilisticTask& task) override
    {
        return std::make_unique<AlgorithmAdaptor>(
            this->template create_search_algorithm<TALRTDP>(
                task,
                stop_consistent_,
                reexpand_traps_,
                successor_sampler_));
    }
};

constexpr auto create_trap_aware_lrtdp_solver =
    [](std::shared_ptr<QSuccessorSampler> successor_sampler,
       TrialTerminationCondition terminate_trial,
       bool reexpand_traps,
       std::shared_ptr<TaskStateSpaceFactory> state_space,
       std::shared_ptr<TaskHeuristicFactory> heuristic,
       std::optional<value_t> report_epsilon,
       bool report_enabled,
       std::string policy_file,
       bool discard_policy,
       bool print_fact_names,
       downward::utils::Verbosity verbosity,
       value_t convergence_epsilon,
       bool dual_bounds,
       std::shared_ptr<PolicyPickerType<false, true>> policy) {
        return std::make_shared<MDPSolver>(
            std::make_shared<TrapAwareLRTDPSolver>(
                convergence_epsilon,
                dual_bounds,
                std::move(policy),
                std::move(successor_sampler),
                terminate_trial,
                reexpand_traps),
            std::move(state_space),
            std::move(heuristic),
            report_epsilon,
            report_enabled,
            std::move(policy_file),
            discard_policy,
            print_fact_names,
            verbosity);
    };

class TrapAwareLRTDPSolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_trap_aware_lrtdp_solver> {
public:
    TrapAwareLRTDPSolverFeature()
        : FunctionFeature(
              "talrtdp",
              Argument(
                  "successor_sampler",
                  "Successor bias for the trials.",
                  add_mdp_type_to_qualified_option<false, true>(
                      {"successor_samplers", "random_successor_sampler()"})),
              Argument(
                  "terminate_trial",
                  "The trial termination condition.",
                  "probfd::algorithms::trap_aware_lrtdp::"
                  "TrialTerminationCondition::consistent"),
              Argument(
                  "reexpand_traps",
                  "Immediately re-expand the collapsed trap state.",
                  "true"),
              get_base_solver_arguments_except_algorithm(),
              get_mdp_hs_base_arguments<false, true>())
    {
        document_title("Trap-aware LRTDP");
        document_synopsis(
            "Supports all MDP types (even non-SSPs) without FRET loop.");
    }
};
} // namespace

namespace probfd::cli::solvers {

void add_ta_lrtdp_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<TrapAwareLRTDPSolverFeature>(
        "probfd",
        "solvers");

    raw_registry.insert_enum_information<TrialTerminationCondition>(
        {"probfd",
         "algorithms",
         "trap_aware_lrtdp",
         "TrialTerminationCondition"},
        {{"terminal", "Stop trials at terminal states"},
         {"consistent", "Stop trials at epsilon consistent states"},
         {"inconsistent", "Stop trials at epsilon inconsistent states"},
         {"revisited", "Stop trials upon revisiting a state"}});
}

} // namespace probfd::cli::solvers
