#include "probfd_cli/solvers/exhaustive_ao.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"

#include "probfd_cli/naming_conventions.h"

#include "probfd_cli/solvers/mdp_heuristic_search_options.h"
#include "probfd_cli/solvers/mdp_solver_options.h"

#include "probfd/solvers/mdp_heuristic_search.h"

#include "probfd/algorithms/exhaustive_ao.h"

#include "language/plugins/raw_registry.h"

#include <memory>
#include <string>

using namespace downward;
using namespace probfd;
using namespace probfd::algorithms;
using namespace probfd::solvers;

using namespace probfd::cli;
using namespace probfd::cli::solvers;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
template <bool Bisimulation>
class ExhaustiveAOSolver : public MDPHeuristicSearch<Bisimulation, false> {
    using OpenListType = OpenList<ActionType<Bisimulation, false>>;

    const std::shared_ptr<OpenListType> open_list_;

public:
    ExhaustiveAOSolver(
        value_t convergence_epsilon,
        bool dual_bounds,
        std::shared_ptr<PolicyPickerType<Bisimulation, false>> policy,
        std::shared_ptr<OpenListType> open_list)
        : MDPHeuristicSearch<Bisimulation, false>(
              convergence_epsilon,
              dual_bounds,
              std::move(policy))
        , open_list_(std::move(open_list))
    {
    }

    std::string get_heuristic_search_name() const override
    {
        return "exhaustive_ao";
    }

    std::unique_ptr<StatisticalMDPAlgorithm>
    create_algorithm(const SharedProbabilisticTask& task) override
    {
        return std::make_unique<AlgorithmAdaptor>(
            this->template create_heuristic_search_algorithm<
                algorithms::exhaustive_ao::ExhaustiveAOSearch>(
                task,
                open_list_));
    }
};

template <bool Bisimulation>
constexpr auto create_exhaustive_ao_solver =
    [](std::shared_ptr<OpenList<ActionType<Bisimulation, false>>> open_list,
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
       std::shared_ptr<PolicyPickerType<Bisimulation, false>> policy) {
        return std::make_shared<MDPSolver>(
            std::make_shared<ExhaustiveAOSolver<Bisimulation>>(
                convergence_epsilon,
                dual_bounds,
                std::move(policy),
                std::move(open_list)),
            std::move(state_space),
            std::move(heuristic),
            report_epsilon,
            report_enabled,
            std::move(policy_file),
            discard_policy,
            print_fact_names,
            verbosity);
    };

template <bool Bisimulation>
class ExhaustiveAOSolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_exhaustive_ao_solver<Bisimulation>> {
    using OpenListType = OpenList<ActionType<Bisimulation, false>>;

public:
    ExhaustiveAOSolverFeature()
        : ExhaustiveAOSolverFeature::FunctionFeature(
              add_wrapper_algo_suffix<Bisimulation, false>("exhaustive_ao"),
              Argument(
                  "open_list",
                  "",
                  add_mdp_type_to_qualified_option<false, false>(
                      {"open_lists", "lifo_open_list()"})),
              get_base_solver_arguments_except_algorithm(),
              get_mdp_hs_arguments<Bisimulation, false>())
    {
        this->document_title("Exhaustive AO* algorithm");
    }
};
} // namespace

namespace probfd::cli::solvers {

void add_exhaustive_ao_solver_features(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugins<ExhaustiveAOSolverFeature>(
        "probfd",
        "solvers");
}

} // namespace probfd::cli::solvers
