#include "probfd_cli/heuristics/merge_and_shrink_heuristic.h"

#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "probfd_cli/heuristics/task_dependent_heuristic_options.h"

#include "probfd_cli/merge_and_shrink/merge_and_shrink_algorithm_options.h"

#include "probfd/heuristics/merge_and_shrink_heuristic.h"

#include "probfd/merge_and_shrink/distances.h"
#include "probfd/merge_and_shrink/factored_mapping.h"
#include "probfd/merge_and_shrink/factored_transition_system.h"
#include "probfd/merge_and_shrink/fts_factory.h"
#include "probfd/merge_and_shrink/label_reductions/label_reduction.h"
#include "probfd/merge_and_shrink/merge_and_shrink_algorithm.h"
#include "probfd/merge_and_shrink/transition_system.h"
#include "probfd/merge_and_shrink/utils.h"

#include "probfd/task_heuristic_factory.h"

#include "downward/utils/log_proxy.h"
#include "downward/utils/validation.h"
#include "downward/utils/verbosity.h"
#include "downward_cli/utils/logging_options.h"
#include "probfd/merge_and_shrink/merge_strategies/merge_strategy_factory.h"
#include "probfd/merge_and_shrink/prune_strategies/prune_strategy.h"

#include <stdexcept>

using namespace std;
using namespace downward;
using namespace probfd;
using namespace probfd::heuristics;
using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::label_reductions;
using namespace probfd::merge_and_shrink::merge_strategies;
using namespace probfd::merge_and_shrink::prune_strategies;
using namespace probfd::merge_and_shrink::shrink_strategies;

using namespace probfd::cli::heuristics;
using namespace probfd::cli::merge_and_shrink;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
void extract_factor(
    std::vector<FactorDistances>& factor_distances,
    FactoredTransitionSystem& fts,
    int index)
{
    /*
      Extract the factor at the given index from the given factored
      transition system, compute goal distances if necessary and store the
      M&S representation, which serves as the heuristic.
    */

    if (auto&& [ts, fm, distances] = fts.extract_factor(index);
        distances->are_goal_distances_computed()) {
        factor_distances.emplace_back(std::move(fm), *distances);
    } else {
        factor_distances.emplace_back(
            std::move(fm),
            fts.get_labels(),
            fts.get_termination_costs(),
            *ts);
    }
}

bool extract_unsolvable_factor(
    utils::LogProxy log,
    std::vector<FactorDistances>& factor_distances,
    FactoredTransitionSystem& fts)
{
    /* Check if there is an unsolvable factor. If so, extract and store it
       and return true. Otherwise, return false. */
    for (const int index : fts) {
        if (!fts.is_factor_solvable(index)) {
            if (log.is_at_least_normal()) {
                log << fts.get_transition_system(index).tag()
                    << "use this unsolvable factor as heuristic." << endl;
            }
            factor_distances.reserve(1);
            extract_factor(factor_distances, fts, index);
            return true;
        }
    }

    return false;
}

class MergeAndShrinkHeuristicFactory final : public TaskHeuristicFactory {
    std::shared_ptr<MergeStrategyFactory> merge_strategy;
    std::shared_ptr<ShrinkStrategy> shrink_strategy;
    std::shared_ptr<LabelReductionFactory> label_reduction_factory;
    std::shared_ptr<PruneStrategy> prune_strategy;
    int max_states;
    int max_states_before_merge;
    int shrink_threshold_before_merge;
    utils::FSeconds main_loop_max_time;
    utils::LogProxy log_;

public:
    explicit MergeAndShrinkHeuristicFactory(
        std::shared_ptr<MergeStrategyFactory> merge_strategy,
        std::shared_ptr<ShrinkStrategy> shrink_strategy,
        std::shared_ptr<PruneStrategy> prune_strategy,
        std::shared_ptr<LabelReductionFactory> label_reduction_factory,
        int max_states,
        int max_states_before_merge,
        int shrink_threshold_before_merge,
        utils::FSeconds main_loop_max_time,
        utils::Verbosity verbosity);

    std::unique_ptr<FDRHeuristic>
    create_object(const SharedProbabilisticTask& task) override;

private:
    void dump_options(utils::LogProxy log) const;
};

MergeAndShrinkHeuristicFactory::MergeAndShrinkHeuristicFactory(
    std::shared_ptr<MergeStrategyFactory> merge_strategy,
    std::shared_ptr<ShrinkStrategy> shrink_strategy,
    std::shared_ptr<PruneStrategy> prune_strategy,
    std::shared_ptr<LabelReductionFactory> label_reduction_factory,
    int max_states,
    int max_states_before_merge,
    int shrink_threshold_before_merge,
    utils::FSeconds main_loop_max_time,
    utils::Verbosity verbosity)
    : merge_strategy(std::move(merge_strategy))
    , shrink_strategy(std::move(shrink_strategy))
    , label_reduction_factory(std::move(label_reduction_factory))
    , prune_strategy(std::move(prune_strategy))
    , max_states(max_states)
    , max_states_before_merge(max_states_before_merge)
    , shrink_threshold_before_merge(shrink_threshold_before_merge)
    , main_loop_max_time(main_loop_max_time)
    , log_(get_log_for_verbosity(verbosity))
{
    handle_shrink_limit_options_defaults(
        this->max_states,
        this->max_states_before_merge,
        this->shrink_threshold_before_merge,
        log_);

    utils::validate_param_gt(
        "max_states_before_merge",
        this->max_states_before_merge,
        0);

    if (this->max_states < this->max_states_before_merge) {
        throw std::invalid_argument(
            "Argument 'max_states' must be >= argument "
            "'max_states_before_merge'");
    }

    if (this->shrink_threshold_before_merge > this->max_states_before_merge) {
        throw std::invalid_argument(
            "Argument 'threshold_before_merge' must be <= argument "
            "'max_states_before_merge'");
    }
}

std::unique_ptr<FDRHeuristic> MergeAndShrinkHeuristicFactory::create_object(
    const SharedProbabilisticTask& task)
{
    log_.println("Initializing merge-and-shrink heuristic...");

    dump_options(log_);

    FactoredTransitionSystem fts =
        create_factored_transition_system(to_refs(task), log_);

    std::unique_ptr<LabelReduction> label_reduction;

    if (label_reduction_factory) {
        label_reduction = label_reduction_factory->create_object(task);
    }

    run_merge_and_shrink_algorithm(
        fts,
        *merge_strategy,
        *shrink_strategy,
        label_reduction.get(),
        *prune_strategy,
        max_states,
        max_states_before_merge,
        shrink_threshold_before_merge,
        main_loop_max_time,
        log_);

    /*
      TODO: This method has quite a bit of fiddling with aspects of
      transition systems and the merge-and-shrink representation (checking
      whether distances have been computed; computing them) that we would
      like to have at a lower level. See also the TODO in
      factored_transition_system.h on improving the interface of that class
      (and also related classes like TransitionSystem etc).
    */

    std::vector<FactorDistances> factor_distances;

    const int num_active_factors = fts.get_num_active_entries();
    if (log_.is_at_least_normal()) {
        log_.println("Number of remaining factors: {}", num_active_factors);
    }

    if (const bool unsolvable =
            extract_unsolvable_factor(log_, factor_distances, fts);
        !unsolvable) {
        // Iterate over remaining factors and extract and store the nontrivial
        // ones.
        for (const int index : fts) {
            if (fts.is_factor_trivial(index)) {
                if (log_.is_at_least_verbose()) {
                    log_ << fts.get_transition_system(index).tag()
                         << "is trivial." << endl;
                }
                continue;
            }

            extract_factor(factor_distances, fts, index);
        }
    }

    if (log_.is_at_least_normal()) {
        log_.println("Number of factors kept: {}", factor_distances.size());
    }

    log_.println("Done initializing merge-and-shrink heuristic.\n");

    return std::make_unique<MergeAndShrinkHeuristic>(
        std::move(factor_distances));
}

void MergeAndShrinkHeuristicFactory::dump_options(utils::LogProxy log) const
{
    if (log.is_at_least_normal()) {
        merge_strategy->dump_options();
        log.println();

        log.println("Options related to size limits and shrinking:");
        log.println("Transition system size limit: {}", max_states);
        log.println(
            "Transition system size limit right before merge: {}",
            max_states_before_merge);
        log.println(
            "Threshold to trigger shrinking right before merge: {}",
            shrink_threshold_before_merge);
        log.println();

        log.print("Prune strategy: ");
        prune_strategy->dump_options(log);
        log.println();

        log.println();

        if (label_reduction_factory) {
            label_reduction_factory->dump_options(log);
        } else {
            log.println("Label reduction disabled");
        }
        log.println();

        log.println("Main loop max time in seconds: {}", main_loop_max_time);
        log.println();
    }
}

constexpr auto create_merge_and_shrink_heuristic =
    [](shared_ptr<MergeStrategyFactory> merge_strategy,
       shared_ptr<ShrinkStrategy> shrink_strategy,
       shared_ptr<PruneStrategy> prune_strategy,
       optional<shared_ptr<LabelReductionFactory>> label_reduction,
       int max_states,
       int max_states_before_merge,
       int threshold_before_merge,
       downward::utils::FSeconds main_loop_max_time,
       downward::utils::Verbosity verbosity) {
        return std::make_shared<MergeAndShrinkHeuristicFactory>(
            std::move(merge_strategy),
            std::move(shrink_strategy),
            std::move(prune_strategy),
            label_reduction.value_or(nullptr),
            max_states,
            max_states_before_merge,
            threshold_before_merge,
            main_loop_max_time,
            verbosity);
    };

class MergeAndShrinkHeuristicFactoryFeature final
    : public SharedFunctionFeature<
          TaskHeuristicFactory,
          create_merge_and_shrink_heuristic> {
public:
    MergeAndShrinkHeuristicFactoryFeature()
        : FunctionFeature(
              "merge_and_shrink_heuristic",
              get_merge_and_shrink_algorithm_arguments(),
              downward::cli::utils::get_log_arguments())
    {
        document_title("Merge-and-shrink heuristic");
        document_synopsis("TODO add a description");
    }
};
} // namespace

namespace probfd::cli::heuristics {

void add_merge_and_shrink_heuristic_feature(Registry& registry)
{
    registry.insert_feature_plugin<MergeAndShrinkHeuristicFactoryFeature>(
        "probfd",
        "heuristics");
}

} // namespace probfd::cli::heuristics
