#include "probfd_cli/solvers/aostar.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "probfd_cli/naming_conventions.h"

#include "probfd_cli/solvers/mdp_heuristic_search_options.h"
#include "probfd_cli/solvers/mdp_solver_options.h"

#include "probfd/algorithms/ao_star.h"

#include <memory>
#include <string>

using namespace downward;
using namespace utils;

using namespace probfd;
using namespace probfd::solvers;
using namespace probfd::algorithms;
using namespace probfd::algorithms::ao_search::ao_star;

using namespace probfd::cli;
using namespace probfd::cli::solvers;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
template <bool Bisimulation>
class AOStarSolver : public MDPHeuristicSearch<Bisimulation, false> {
    using Sampler = SuccessorSampler<ActionType<Bisimulation, false>>;

    const std::shared_ptr<Sampler> successor_sampler_;

public:
    AOStarSolver(
        value_t convergence_epsilon,
        bool dual_bounds,
        std::shared_ptr<PolicyPickerType<Bisimulation, false>> policy,
        std::shared_ptr<Sampler> sampler)
        : MDPHeuristicSearch<Bisimulation, false>(
              convergence_epsilon,
              dual_bounds,
              std::move(policy))
        , successor_sampler_(std::move(sampler))
    {
    }

    std::string get_heuristic_search_name() const override
    {
        return "aostar";
    }

    std::unique_ptr<StatisticalMDPAlgorithm>
    create_algorithm(const SharedProbabilisticTask& task) override
    {
        return std::make_unique<AlgorithmAdaptor>(
            this->template create_heuristic_search_algorithm<AOStar>(
                task,
                successor_sampler_));
    }
};

template <bool Bisimulation>
constexpr auto create_ao_star_solver =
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
       std::shared_ptr<PolicyPickerType<Bisimulation, false>> policy,
       std::shared_ptr<SuccessorSampler<ActionType<Bisimulation, false>>>
           successor_sampler) {
        return std::make_shared<MDPSolver>(
            std::make_shared<AOStarSolver<Bisimulation>>(
                convergence_epsilon,
                dual_bounds,
                std::move(policy),
                std::move(successor_sampler)),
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
class AOStarSolverFeature
    : public SharedFunctionFeature<
          TaskSolverFactory,
          create_ao_star_solver<Bisimulation>> {
    using Sampler = SuccessorSampler<ActionType<Bisimulation, false>>;

public:
    AOStarSolverFeature()
        : AOStarSolverFeature::FunctionFeature(
              add_wrapper_algo_suffix<Bisimulation, false>("aostar"),
              get_base_solver_arguments_except_algorithm(),
              get_mdp_hs_arguments<Bisimulation, false>(),
              Argument(
                  "successor_sampler",
                  "",
                  add_mdp_type_to_qualified_option<false, false>(
                      {"successor_samplers", "arbitrary_successor_sampler()"})))
    {
        this->document_title("AO* algorithm");
    }
};
} // namespace

namespace probfd::cli::solvers {

void add_aostar_solver_features(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugins<AOStarSolverFeature>(
        "probfd",
        "solvers");
}

} // namespace probfd::cli::solvers
