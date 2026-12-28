#include "probfd_cli/solvers/ta_depth_first_heuristic_search.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd_cli/naming_conventions.h"

#include "probfd_cli/solvers/mdp_heuristic_search_options.h"
#include "probfd_cli/solvers/mdp_solver_options.h"

#include "probfd/algorithms/open_list.h"
#include "probfd/algorithms/trap_aware_dfhs.h"

#include "probfd/solvers/mdp_heuristic_search.h"

#include <memory>
#include <string>

using namespace downward;
using namespace utils;

using namespace probfd;
using namespace probfd::solvers;
using namespace probfd::algorithms;
using namespace probfd::algorithms::trap_aware_dfhs;

using namespace probfd::cli;
using namespace probfd::cli::solvers;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
using QOpenList = OpenList<quotients::QuotientAction<OperatorID>>;

class TrapAwareDFHSSolver : public MDPHeuristicSearchBase<false, true> {
    template <typename State, typename Action, bool Interval>
    using Algorithm = TADepthFirstHeuristicSearch<State, Action, Interval>;

    const std::shared_ptr<QOpenList> open_list_;
    const bool forward_updates_;
    const BacktrackingUpdateType backward_updates_;
    const bool cutoff_tip_;
    const bool cutoff_inconsistent_;
    const bool labeling_;
    const bool reexpand_traps_;

public:
    TrapAwareDFHSSolver(
        value_t convergence_epsilon,
        bool dual_bounds,
        std::shared_ptr<PolicyPickerType<false, true>> policy,
        std::shared_ptr<QOpenList> open_list,
        bool fwup,
        BacktrackingUpdateType bwup,
        bool cutoff_tip,
        bool cutoff_inconsistent,
        bool labeling,
        bool reexpand_traps)
        : MDPHeuristicSearchBase<false, true>(
              convergence_epsilon,
              dual_bounds,
              std::move(policy))
        , open_list_(std::move(open_list))
        , forward_updates_(fwup)
        , backward_updates_(bwup)
        , cutoff_tip_(cutoff_tip)
        , cutoff_inconsistent_(cutoff_inconsistent)
        , labeling_(labeling)
        , reexpand_traps_(reexpand_traps)
    {
    }

    std::string get_algorithm_name() const override
    {
        return "tadfhs";
    }

    std::string get_heuristic_search_name() const override
    {
        return "";
    }

    std::unique_ptr<StatisticalMDPAlgorithm>
    create_algorithm(const SharedProbabilisticTask& task) override
    {
        return std::make_unique<AlgorithmAdaptor>(
            this->template create_search_algorithm<Algorithm>(
                task,
                forward_updates_,
                backward_updates_,
                cutoff_tip_,
                cutoff_inconsistent_,
                labeling_,
                reexpand_traps_));
    }
};

constexpr auto create_trap_aware_dfhs_solver =
    [](std::shared_ptr<QOpenList> open_list,
       bool fwup,
       BacktrackingUpdateType bwup,
       bool cutoff_tip,
       bool cutoff_inconsistent,
       bool labeling,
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
            std::make_shared<TrapAwareDFHSSolver>(
                convergence_epsilon,
                dual_bounds,
                std::move(policy),
                std::move(open_list),
                fwup,
                bwup,
                cutoff_tip,
                cutoff_inconsistent,
                labeling,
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

class TrapAwareDFHSSolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_trap_aware_dfhs_solver> {
public:
    TrapAwareDFHSSolverFeature()
        : FunctionFeature(
              "tadfhs",
              Argument(
                  "open_list",
                  "Ordering in which successors are considered during policy "
                  "exploration.",
                  add_mdp_type_to_qualified_option<false, true>(
                      {"open_lists", "lifo_open_list()"})),
              Argument(
                  "fwup",
                  "Value updates on the way down of exploration.",
                  "true"),
              Argument(
                  "bwup",
                  "Value updates on the way back of exploration",
                  "probfd::algorithms::trap_aware_dfhs::"
                  "BacktrackingUpdateType::on_demand"),
              Argument(
                  "cutoff_tip",
                  "Do not follow tip states during policy exploration.",
                  "true"),
              Argument(
                  "cutoff_inconsistent",
                  "Do not expand states whose values have changed during the "
                  "forward "
                  "updates.",
                  "true"),
              Argument("labeling", "Label states as solved.", "true"),
              Argument(
                  "reexpand_traps",
                  "Immediately re-expand the collapsed trap state.",
                  "true"),
              get_base_solver_arguments_except_algorithm(),
              get_mdp_hs_base_arguments<false, true>())
    {
        document_title("Trap-aware depth-first heuristic search family");
        document_synopsis(
            "Supports all MDPs (even non-SSPs) without FRET loop.");
    }
};

constexpr auto create_trap_aware_ilao_solver =
    [](std::shared_ptr<QOpenList> open_list,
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
            std::make_shared<TrapAwareDFHSSolver>(
                convergence_epsilon,
                dual_bounds,
                std::move(policy),
                std::move(open_list),
                false,
                BacktrackingUpdateType::SINGLE,
                true,
                false,
                false,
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

class TrapAwareILAOSolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_trap_aware_ilao_solver> {
public:
    TrapAwareILAOSolverFeature()
        : FunctionFeature(
              "tailao",
              Argument(
                  "open_list",
                  "Ordering in which successors are considered during policy "
                  "exploration.",
                  add_mdp_type_to_qualified_option<false, true>(
                      {"open_lists", "lifo_open_list()"})),
              Argument(
                  "reexpand_traps",
                  "Immediately re-expand the collapsed trap state.",
                  "true"),
              get_base_solver_arguments_except_algorithm(),
              get_mdp_hs_base_arguments<false, true>())
    {
        document_title(
            "iLAO* variant of trap-aware depth-first heuristic search");
    }
};

constexpr auto create_trap_aware_lilao_solver =
    [](std::shared_ptr<QOpenList> open_list,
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
            std::make_shared<TrapAwareDFHSSolver>(
                convergence_epsilon,
                dual_bounds,
                std::move(policy),
                std::move(open_list),
                false,
                BacktrackingUpdateType::SINGLE,
                true,
                false,
                true,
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

class TrapAwareLILAOSolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_trap_aware_lilao_solver> {
public:
    TrapAwareLILAOSolverFeature()
        : FunctionFeature(
              "talilao",
              Argument(
                  "open_list",
                  "Ordering in which successors are considered during policy "
                  "exploration.",
                  add_mdp_type_to_qualified_option<false, true>(
                      {"open_lists", "lifo_open_list()"})),
              Argument(
                  "reexpand_traps",
                  "Immediately re-expand the collapsed trap state.",
                  "true"),
              get_base_solver_arguments_except_algorithm(),
              get_mdp_hs_base_arguments<false, true>())
    {
        document_title(
            "Labelled iLAO* variant of trap-aware depth-first "
            "heuristic search");
    }
};

constexpr auto create_trap_aware_hdp_solver =
    [](std::shared_ptr<QOpenList> open_list,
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
            std::make_shared<TrapAwareDFHSSolver>(
                convergence_epsilon,
                dual_bounds,
                std::move(policy),
                std::move(open_list),
                true,
                BacktrackingUpdateType::ON_DEMAND,
                false,
                true,
                false,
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

class TrapAwareHDPSolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_trap_aware_hdp_solver> {
public:
    TrapAwareHDPSolverFeature()
        : FunctionFeature(
              "tahdp",
              Argument(
                  "open_list",
                  "Ordering in which successors are considered during policy "
                  "exploration.",
                  add_mdp_type_to_qualified_option<false, true>(
                      {"open_lists", "lifo_open_list()"})),
              Argument(
                  "reexpand_traps",
                  "Immediately re-expand the collapsed trap state.",
                  "true"),
              get_base_solver_arguments_except_algorithm(),
              get_mdp_hs_base_arguments<false, true>())
    {
        document_title(
            "HDP variant of trap-aware depth-first heuristic search");
    }
};
} // namespace

namespace probfd::cli::solvers {

void add_ta_depth_first_heuristic_search_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<TrapAwareDFHSSolverFeature>(
        "probfd",
        "solvers");
    raw_registry.insert_feature_plugin<TrapAwareILAOSolverFeature>(
        "probfd",
        "solvers");
    raw_registry.insert_feature_plugin<TrapAwareLILAOSolverFeature>(
        "probfd",
        "solvers");
    raw_registry.insert_feature_plugin<TrapAwareHDPSolverFeature>(
        "probfd",
        "solvers");

    raw_registry.insert_enum_information<BacktrackingUpdateType>(
        {"probfd", "algorithms", "trap_aware_dfhs", "BacktrackingUpdateType"},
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
