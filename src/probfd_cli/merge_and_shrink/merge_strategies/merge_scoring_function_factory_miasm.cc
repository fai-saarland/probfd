#include "probfd_cli/merge_and_shrink/merge_strategies/merge_scoring_function_factory_miasm.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory_miasm.h"

#include "probfd/merge_and_shrink/distances.h"
#include "probfd/merge_and_shrink/shrink_strategies/shrink_strategy.h"
#include "probfd/merge_and_shrink/transition_system.h"

#include "probfd_cli/merge_and_shrink/merge_and_shrink_algorithm_options.h"

#include "downward/utils/log_proxy.h"
#include "downward/utils/markup.h"
#include "downward/utils/verbosity.h"

using namespace std;
using namespace downward;
using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::merge_strategies;
using namespace probfd::merge_and_shrink::shrink_strategies;
using namespace probfd::cli::merge_and_shrink;
using namespace probfd::cli::merge_and_shrink::merge_strategies;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
constexpr auto create_merge_scoring_function_miasm =
    [](shared_ptr<ShrinkStrategy> shrink_strategy,
       int max_states,
       int max_states_before_merge,
       int threshold_before_merge,
       bool use_caching) {
        return std::make_shared<MergeScoringFunctionFactoryMIASM>(
            std::move(shrink_strategy),
            max_states,
            max_states_before_merge,
            threshold_before_merge,
            use_caching,
            utils::get_log_for_verbosity(utils::Verbosity::NORMAL));
    };

class MergeScoringFunctionMIASMFeature
    : public SharedFunctionFeature<
          MergeScoringFunctionFactory,
          create_merge_scoring_function_miasm> {
public:
    MergeScoringFunctionMIASMFeature()
        : FunctionFeature(
              "sf_miasm",
              Argument(
                  "shrink_strategy",
                  "We recommend setting this to match the shrink strategy "
                  "configuration "
                  "given to {{{merge_and_shrink_heuristic}}}, see note below."),
              get_transition_system_size_limit_arguments(),
              Argument(
                  "use_caching",
                  "Cache scores for merge candidates. IMPORTANT! This only "
                  "works "
                  "under the assumption that the merge-and-shrink algorithm "
                  "only "
                  "uses exact label reduction and does not (non-exactly) "
                  "shrink "
                  "factors other than those being merged in the current "
                  "iteration. "
                  "In this setting, the MIASM score of a merge candidate is "
                  "constant "
                  "over merge-and-shrink iterations. If caching is enabled, "
                  "only the "
                  "scores for the new merge candidates need to be computed.",
                  "true"))
    {
        document_title("MIASM");
        document_synopsis(
            "This scoring function favors merging transition systems such that "
            "in "
            "their product, there are many dead states, which can then be "
            "pruned "
            "without sacrificing information. In particular, the score it "
            "assigns "
            "to a product is the ratio of alive states to the total number of "
            "states. To compute this score, this class thus computes the "
            "product "
            "of all pairs of transition systems, potentially copying and "
            "shrinking "
            "the transition systems before if otherwise their product would "
            "exceed "
            "the specified size limits. A stateless merge strategy using this "
            "scoring function is called dyn-MIASM (nowadays also called "
            "sbMIASM "
            "for score-based MIASM) and is described in the following paper:" +
            utils::format_conference_reference(
                {"Silvan Sievers", "Martin Wehrle", "Malte Helmert"},
                "An Analysis of Merge Strategies for Merge-and-Shrink "
                "Heuristics",
                "https://ai.dmi.unibas.ch/papers/sievers-et-al-icaps2016.pdf",
                "Proceedings of the 26th International Conference on Planning "
                "and "
                "Scheduling (ICAPS 2016)",
                "2358-2366",
                "AAAI Press",
                "2016"));

        // TODO: use shrink strategy and limit options from
        // MergeAndShrinkHeuristic instead of having the identical options here
        // again.

        document_note(
            "Note",
            "To obtain the configurations called dyn-MIASM described in the "
            "paper, "
            "use the following configuration of the merge-and-shrink heuristic "
            "and adapt the tie-breaking criteria of {{{total_order}}} as "
            "desired:\n"
            "{{{\nusing namespace probfd::heuristics,"
            " probfd::merge_and_shrink in merge_and_shrink_heuristic("
            "merge_strategy=merge_stateless("
            "merge_selector=score_based_filtering(scoring_functions=["
            "sf_miasm(shrink_strategy=shrink_bisimulation(),max_states=50000,"
            "threshold_before_merge=1),total_order("
            "atomic_ts_order=AtomicTSOrder::reverse_level,"
            "product_ts_order=ProductTSOrder::new_to_old,"
            "atomic_before_product=true)])),"
            "shrink_strategy=shrink_bisimulation(),label_reduction=exact("
            "before_shrinking=true,before_merging=false),max_states=50000,"
            "threshold_before_merge=1)\n}}}");
        document_note(
            "Note",
            "Unless you know what you are doing, we recommend using the same "
            "options related to shrinking for {{{sf_miasm}}} as for "
            "{{{merge_and_shrink_heuristic}}}, i.e. the options "
            "{{{shrink_strategy}}}, {{{"
            "max_states}}}, and {{{threshold_before_merge}}} should be set "
            "identically. Furthermore, as this scoring function maximizes the "
            "amount of possible pruning, merge-and-shrink should be configured "
            "to "
            "use full pruning, i.e. {{{prune_strategy=prune_alive()}}}.");
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink::merge_strategies {

void add_merge_scoring_function_miasm_feature(Registry& registry)
{
    registry.insert_feature_plugin<MergeScoringFunctionMIASMFeature>(
        "probfd",
        "merge_and_shrink");
}

} // namespace probfd::cli::merge_and_shrink
