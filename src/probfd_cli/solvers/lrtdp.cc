#include "probfd_cli/solvers/lrtdp.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"

#include "probfd_cli/naming_conventions.h"

#include "probfd_cli/solvers/mdp_heuristic_search_options.h"
#include "probfd_cli/solvers/mdp_solver_options.h"

#include "probfd/algorithms/lrtdp.h"

#include "downward/utils/log_proxy.h"
#include "downward/utils/verbosity.h"

#include "language/plugins/registry.h"

#include <memory>
#include <string>

using namespace downward;
using namespace utils;

using namespace probfd;
using namespace probfd::solvers;
using namespace probfd::algorithms;
using namespace probfd::algorithms::lrtdp;

using namespace probfd::cli;
using namespace probfd::cli::solvers;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
template <bool Bisimulation, bool Fret>
class LRTDPSolver : public MDPHeuristicSearch<Bisimulation, Fret> {
    using Sampler = SuccessorSampler<ActionType<Bisimulation, Fret>>;

    const std::shared_ptr<Sampler> successor_sampler_;
    const TrialTerminationCondition trial_termination_;

public:
    /*
      The verbosity is only used to warn about unsafe trial termination
      conditions within FRET.
    */
    LRTDPSolver(
        value_t convergence_epsilon,
        bool dual_bounds,
        std::shared_ptr<PolicyPickerType<Bisimulation, Fret>> policy,
        std::shared_ptr<Sampler> successor_sampler,
        TrialTerminationCondition trial_termination,
        Verbosity)
        requires(!Fret)
        : MDPHeuristicSearch<Bisimulation, Fret>(
              convergence_epsilon,
              dual_bounds,
              std::move(policy))
        , successor_sampler_(std::move(successor_sampler))
        , trial_termination_(trial_termination)
    {
    }

    LRTDPSolver(
        value_t convergence_epsilon,
        bool dual_bounds,
        std::shared_ptr<PolicyPickerType<Bisimulation, Fret>> policy,
        bool fret_on_policy,
        std::shared_ptr<Sampler> successor_sampler,
        TrialTerminationCondition trial_termination,
        Verbosity verbosity)
        requires Fret
        : MDPHeuristicSearch<Bisimulation, Fret>(
              convergence_epsilon,
              dual_bounds,
              std::move(policy),
              fret_on_policy)
        , successor_sampler_(std::move(successor_sampler))
        , trial_termination_(trial_termination)
    {
        using enum TrialTerminationCondition;

        if (trial_termination != CONSISTENT && trial_termination != REVISITED) {
            LogProxy log = get_log_for_verbosity(verbosity);
            if (log.is_warning()) {
                log.println(
                    "Warning: LRTDP is run within FRET with an unsafe "
                    "trial termination condition! LRTDP's trials may "
                    "get stuck in cycles.");
            }
        }
    }

    std::string get_heuristic_search_name() const override
    {
        return "lrtdp";
    }

    std::unique_ptr<StatisticalMDPAlgorithm>
    create_algorithm(const SharedProbabilisticTask& task) override
    {
        return std::make_unique<AlgorithmAdaptor>(
            this->template create_heuristic_search_algorithm<LRTDP>(
                task,
                trial_termination_,
                successor_sampler_));
    }
};

// Without FRET. The solver and LRTDP both use the verbosity.
template <bool Bisimulation, bool Fret>
constexpr auto create_lrtdp_solver =
    [](std::shared_ptr<TaskStateSpaceFactory> state_space,
       std::shared_ptr<TaskHeuristicFactory> heuristic,
       std::optional<value_t> report_epsilon,
       bool report_enabled,
       std::string policy_file,
       bool discard_policy,
       bool print_fact_names,
       downward::utils::Verbosity verbosity,
       value_t convergence_epsilon,
       bool dual_bounds,
       std::shared_ptr<PolicyPickerType<Bisimulation, Fret>> policy,
       std::shared_ptr<SuccessorSampler<ActionType<Bisimulation, Fret>>>
           successor_sampler,
       TrialTerminationCondition trial_termination) {
        return std::make_shared<MDPSolver>(
            std::make_shared<LRTDPSolver<Bisimulation, Fret>>(
                convergence_epsilon,
                dual_bounds,
                std::move(policy),
                std::move(successor_sampler),
                trial_termination,
                verbosity),
            std::move(state_space),
            std::move(heuristic),
            report_epsilon,
            report_enabled,
            std::move(policy_file),
            discard_policy,
            print_fact_names,
            verbosity);
    };

// With FRET, the heuristic search also reads fret_on_policy.
template <bool Bisimulation>
constexpr auto create_lrtdp_solver<Bisimulation, true> =
    [](std::shared_ptr<TaskStateSpaceFactory> state_space,
       std::shared_ptr<TaskHeuristicFactory> heuristic,
       std::optional<value_t> report_epsilon,
       bool report_enabled,
       std::string policy_file,
       bool discard_policy,
       bool print_fact_names,
       downward::utils::Verbosity verbosity,
       value_t convergence_epsilon,
       bool dual_bounds,
       std::shared_ptr<PolicyPickerType<Bisimulation, true>> policy,
       bool fret_on_policy,
       std::shared_ptr<SuccessorSampler<ActionType<Bisimulation, true>>>
           successor_sampler,
       TrialTerminationCondition trial_termination) {
        return std::make_shared<MDPSolver>(
            std::make_shared<LRTDPSolver<Bisimulation, true>>(
                convergence_epsilon,
                dual_bounds,
                std::move(policy),
                fret_on_policy,
                std::move(successor_sampler),
                trial_termination,
                verbosity),
            std::move(state_space),
            std::move(heuristic),
            report_epsilon,
            report_enabled,
            std::move(policy_file),
            discard_policy,
            print_fact_names,
            verbosity);
    };

template <bool Bisimulation, bool Fret>
class LRTDPSolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_lrtdp_solver<Bisimulation, Fret>> {
    using Sampler = SuccessorSampler<ActionType<Bisimulation, Fret>>;

public:
    LRTDPSolverFeature()
        : LRTDPSolverFeature::FunctionFeature(
              add_wrapper_algo_suffix<Bisimulation, Fret>("lrtdp"),
              get_base_solver_arguments_except_algorithm(),
              get_mdp_hs_arguments<Bisimulation, Fret>(),
              Argument(
                  "successor_sampler",
                  "",
                  add_mdp_type_to_qualified_option<false, Fret>(
                      {"successor_samplers", "random_successor_sampler()"})),
              Argument(
                  "trial_termination",
                  "",
                  "probfd::algorithms::lrtdp::TrialTerminationCondition::"
                  "terminal"))
    {
        this->document_title("Labelled Real-Time Dynamic Programming");
    }
};
} // namespace

namespace probfd::cli::solvers {

void add_lrtdp_features(Registry& registry)
{
    registry.insert_feature_plugins<LRTDPSolverFeature>("probfd", "solvers");

    registry.insert_enum_information<TrialTerminationCondition>(
        {"probfd", "algorithms", "lrtdp", "TrialTerminationCondition"},
        {{"terminal", "Stop trials at terminal states"},
         {"consistent", "Stop trials at epsilon consistent states"},
         {"inconsistent", "Stop trials at epsilon inconsistent states"},
         {"revisited", "Stop trials upon revisiting a state"}});
}

} // namespace probfd::cli::solvers
