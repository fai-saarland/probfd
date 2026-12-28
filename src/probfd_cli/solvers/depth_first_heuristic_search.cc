#include "probfd_cli/solvers/depth_first_heuristic_search.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"

#include "probfd_cli/naming_conventions.h"

#include "probfd_cli/solvers/mdp_heuristic_search_options.h"
#include "probfd_cli/solvers/mdp_solver_options.h"

#include "probfd/algorithms/depth_first_heuristic_search.h"

#include "language/plugins/raw_registry.h"

#include <memory>
#include <stdexcept>
#include <string>

using namespace downward;
using namespace probfd;
using namespace probfd::algorithms;
using namespace probfd::algorithms::heuristic_depth_first_search;
using namespace probfd::solvers;

using namespace probfd::cli;
using namespace probfd::cli::solvers;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
template <bool Bisimulation, bool Fret>
class DFHSSolver : public MDPHeuristicSearch<Bisimulation, Fret> {
    template <typename State, typename Action, bool Interval>
    using Algorithm = HeuristicDepthFirstSearch<State, Action, Interval>;

    const std::string name_;

    const bool forward_updates_;
    const BacktrackingUpdateType backward_updates_;
    const bool cutoff_tip_states_;
    const bool cutoff_inconsistent_;
    const bool labeling_;

    static void check_arguments(
        bool fwup,
        BacktrackingUpdateType bwup,
        bool cutoff_tip,
        bool cutoff_inconsistent,
        bool labeling)
    {
        using enum BacktrackingUpdateType;

        if (!fwup) {
            if (cutoff_inconsistent) {
                throw std::invalid_argument(
                    "cutoff_inconsistent requires forward updates!");
            }
            if (bwup == ON_DEMAND) {
                if (cutoff_tip) {
                    throw std::invalid_argument(
                        "ondemand backward updates require forward updates or "
                        "cutoff_tip=false!");
                }
            } else if (bwup == DISABLED && labeling) {
                throw std::invalid_argument(
                    "either value_iteration, forward_updates, or "
                    "backward_updates must be enabled!");
            }
        }
    }

public:
    DFHSSolver(
        value_t convergence_epsilon,
        bool dual_bounds,
        std::shared_ptr<PolicyPickerType<Bisimulation, Fret>> policy,
        std::string variant_name,
        bool fwup,
        BacktrackingUpdateType bwup,
        bool cutoff_tip,
        bool cutoff_inconsistent,
        bool labeling)
        requires(!Fret)
        : MDPHeuristicSearch<Bisimulation, Fret>(
              convergence_epsilon,
              dual_bounds,
              std::move(policy))
        , name_(std::move(variant_name))
        , forward_updates_(fwup)
        , backward_updates_(bwup)
        , cutoff_tip_states_(cutoff_tip)
        , cutoff_inconsistent_(cutoff_inconsistent)
        , labeling_(labeling)
    {
        check_arguments(fwup, bwup, cutoff_tip, cutoff_inconsistent, labeling);
    }

    DFHSSolver(
        value_t convergence_epsilon,
        bool dual_bounds,
        std::shared_ptr<PolicyPickerType<Bisimulation, Fret>> policy,
        bool fret_on_policy,
        std::string variant_name,
        bool fwup,
        BacktrackingUpdateType bwup,
        bool cutoff_tip,
        bool cutoff_inconsistent,
        bool labeling)
        requires Fret
        : MDPHeuristicSearch<Bisimulation, Fret>(
              convergence_epsilon,
              dual_bounds,
              std::move(policy),
              fret_on_policy)
        , name_(std::move(variant_name))
        , forward_updates_(fwup)
        , backward_updates_(bwup)
        , cutoff_tip_states_(cutoff_tip)
        , cutoff_inconsistent_(cutoff_inconsistent)
        , labeling_(labeling)
    {
        check_arguments(fwup, bwup, cutoff_tip, cutoff_inconsistent, labeling);
    }

    std::string get_heuristic_search_name() const override
    {
        return name_;
    }

    std::unique_ptr<StatisticalMDPAlgorithm>
    create_algorithm(const SharedProbabilisticTask& task) override
    {
        return std::make_unique<AlgorithmAdaptor>(
            this->template create_heuristic_search_algorithm<Algorithm>(
                task,
                forward_updates_,
                backward_updates_,
                cutoff_tip_states_,
                cutoff_inconsistent_,
                labeling_));
    }
};

// Without FRET.
template <bool Bisimulation, bool Fret>
constexpr auto create_dfhs_solver =
    [](bool labeling,
       bool fwup,
       BacktrackingUpdateType bwup,
       bool cutoff_inconsistent,
       bool cutoff_tip,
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
       std::shared_ptr<PolicyPickerType<Bisimulation, Fret>> policy) {
        return std::make_shared<MDPSolver>(
            std::make_shared<DFHSSolver<Bisimulation, Fret>>(
                convergence_epsilon,
                dual_bounds,
                std::move(policy),
                "dfhs",
                fwup,
                bwup,
                cutoff_tip,
                cutoff_inconsistent,
                labeling),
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
constexpr auto create_dfhs_solver<Bisimulation, true> =
    [](bool labeling,
       bool fwup,
       BacktrackingUpdateType bwup,
       bool cutoff_inconsistent,
       bool cutoff_tip,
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
       std::shared_ptr<PolicyPickerType<Bisimulation, true>> policy,
       bool fret_on_policy) {
        return std::make_shared<MDPSolver>(
            std::make_shared<DFHSSolver<Bisimulation, true>>(
                convergence_epsilon,
                dual_bounds,
                std::move(policy),
                fret_on_policy,
                "dfhs",
                fwup,
                bwup,
                cutoff_tip,
                cutoff_inconsistent,
                labeling),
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
class DFHSSolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_dfhs_solver<Bisimulation, Fret>> {
public:
    DFHSSolverFeature()
        : DFHSSolverFeature::FunctionFeature(
              add_wrapper_algo_suffix<Bisimulation, Fret>("dfhs"),
              Argument("labeling", ""),
              Argument("fwup", ""),
              Argument("bwup", ""),
              Argument("cutoff_inconsistent", ""),
              Argument("cutoff_tip", ""),
              get_base_solver_arguments_except_algorithm(),
              get_mdp_hs_arguments<Bisimulation, Fret>())
    {
        this->document_title("Depth-first heuristic search family");
    }
};

// Without FRET.
template <bool Bisimulation, bool Fret>
constexpr auto create_ilao_solver =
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
       std::shared_ptr<PolicyPickerType<Bisimulation, Fret>> policy) {
        return std::make_shared<MDPSolver>(
            std::make_shared<DFHSSolver<Bisimulation, Fret>>(
                convergence_epsilon,
                dual_bounds,
                std::move(policy),
                "ilao",
                false,
                BacktrackingUpdateType::SINGLE,
                true,
                false,
                false),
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
constexpr auto create_ilao_solver<Bisimulation, true> =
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
       bool fret_on_policy) {
        return std::make_shared<MDPSolver>(
            std::make_shared<DFHSSolver<Bisimulation, true>>(
                convergence_epsilon,
                dual_bounds,
                std::move(policy),
                fret_on_policy,
                "ilao",
                false,
                BacktrackingUpdateType::SINGLE,
                true,
                false,
                false),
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
class ILAOSolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_ilao_solver<Bisimulation, Fret>> {
public:
    ILAOSolverFeature()
        : ILAOSolverFeature::FunctionFeature(
              add_wrapper_algo_suffix<Bisimulation, Fret>("ilao"),
              get_base_solver_arguments_except_algorithm(),
              get_mdp_hs_arguments<Bisimulation, Fret>())
    {
        this->document_title("iLAO* variant of depth-first heuristic search");
    }
};

// Without FRET.
template <bool Bisimulation, bool Fret>
constexpr auto create_lilao_solver =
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
       std::shared_ptr<PolicyPickerType<Bisimulation, Fret>> policy) {
        return std::make_shared<MDPSolver>(
            std::make_shared<DFHSSolver<Bisimulation, Fret>>(
                convergence_epsilon,
                dual_bounds,
                std::move(policy),
                "lilao",
                false,
                BacktrackingUpdateType::SINGLE,
                true,
                false,
                true),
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
constexpr auto create_lilao_solver<Bisimulation, true> =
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
       bool fret_on_policy) {
        return std::make_shared<MDPSolver>(
            std::make_shared<DFHSSolver<Bisimulation, true>>(
                convergence_epsilon,
                dual_bounds,
                std::move(policy),
                fret_on_policy,
                "lilao",
                false,
                BacktrackingUpdateType::SINGLE,
                true,
                false,
                true),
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
class LILAOSolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_lilao_solver<Bisimulation, Fret>> {
public:
    LILAOSolverFeature()
        : LILAOSolverFeature::FunctionFeature(
              add_wrapper_algo_suffix<Bisimulation, Fret>("lilao"),
              get_base_solver_arguments_except_algorithm(),
              get_mdp_hs_arguments<Bisimulation, Fret>())
    {
        this->document_title("Labelled variant of iLAO*");
    }
};

// Without FRET.
template <bool Bisimulation, bool Fret>
constexpr auto create_hdp_solver =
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
       std::shared_ptr<PolicyPickerType<Bisimulation, Fret>> policy) {
        return std::make_shared<MDPSolver>(
            std::make_shared<DFHSSolver<Bisimulation, Fret>>(
                convergence_epsilon,
                dual_bounds,
                std::move(policy),
                "hdp",
                true,
                BacktrackingUpdateType::ON_DEMAND,
                false,
                true,
                false),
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
constexpr auto create_hdp_solver<Bisimulation, true> =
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
       bool fret_on_policy) {
        return std::make_shared<MDPSolver>(
            std::make_shared<DFHSSolver<Bisimulation, true>>(
                convergence_epsilon,
                dual_bounds,
                std::move(policy),
                fret_on_policy,
                "hdp",
                true,
                BacktrackingUpdateType::ON_DEMAND,
                false,
                true,
                false),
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
class HDPSolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_hdp_solver<Bisimulation, Fret>> {
public:
    HDPSolverFeature()
        : HDPSolverFeature::FunctionFeature(
              add_wrapper_algo_suffix<Bisimulation, Fret>("hdp"),
              get_base_solver_arguments_except_algorithm(),
              get_mdp_hs_arguments<Bisimulation, Fret>())
    {
        this->document_title("HDP variant of depth-first heuristic search");
    }
};
} // namespace

namespace probfd::cli::solvers {

void add_depth_first_heuristic_search_features(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugins<DFHSSolverFeature>("probfd", "solvers");
    raw_registry.insert_feature_plugins<ILAOSolverFeature>("probfd", "solvers");
    raw_registry.insert_feature_plugins<LILAOSolverFeature>(
        "probfd",
        "solvers");
    raw_registry.insert_feature_plugins<HDPSolverFeature>("probfd", "solvers");

    raw_registry.insert_enum_information<BacktrackingUpdateType>(
        {"probfd",
         "algorithms",
         "heuristic_depth_first_search",
         "BacktrackingUpdateType"},
        {{"disabled",
          "No update is performed when backtracking from a state during the "
          "dfs "
          "exploration."},
         {"on_demand",
          "An update is performed when backtracking from a state during the "
          "dfs "
          "exploration, but only if a previous forward update was made and did "
          "not "
          "result in an epsilon-consistent value. Requires forward updates to "
          "be "
          "enabled, or tip exploration cutoff to be disabled."},
         {"single",
          "An update is always performed when backtracking from a state during "
          "the "
          "dfs exploration."}});
}

} // namespace probfd::cli::solvers
