#include "probfd_cli/merge_and_shrink/merge_strategies/merge_scoring_function_factory_dfp.h"

#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory_dfp.h"

#include "probfd/merge_and_shrink/distances.h"
#include "probfd/merge_and_shrink/transition_system.h"

#include "downward/utils/markup.h"

using namespace std;
using namespace downward;
using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::merge_strategies;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class MergeScoringFunctionDFPFeature
    : public SharedFunctionFeature<
          MergeScoringFunctionFactory,
          construct_shared<MergeScoringFunctionFactoryDFP>> {
public:
    MergeScoringFunctionDFPFeature()
        : FunctionFeature("dfp")
    {
        document_title("DFP scoring");
        document_synopsis(
            "This scoring function computes the 'DFP' score as descrdibed in "
            "the "
            "paper \"Directed model checking with distance-preserving "
            "abstractions\" "
            "by Draeger, Finkbeiner and Podelski (SPIN 2006), adapted to "
            "planning in "
            "the following paper:" +
            utils::format_conference_reference(
                {"Silvan Sievers", "Martin Wehrle", "Malte Helmert"},
                "Generalized Label Reduction for Merge-and-Shrink Heuristics",
                "https://ai.dmi.unibas.ch/papers/sievers-et-al-aaai2014.pdf",
                "Proceedings of the 28th AAAI Conference on Artificial"
                " Intelligence (AAAI 2014)",
                "2358-2366",
                "AAAI Press",
                "2014"));

        document_note(
            "Note",
            "To obtain the configurations called DFP-B-50K described in the "
            "paper, "
            "use the following configuration of the merge-and-shrink heuristic "
            "and adapt the tie-breaking criteria of {{{total_order}}} as "
            "desired:\n"
            "{{{\nusing namespace probfd::heuristics,"
            " probfd::merge_and_shrink in merge_and_shrink_heuristic("
            "merge_strategy=merge_stateless("
            "merge_selector=score_based_filtering(scoring_functions=["
            "goal_relevance(),dfp(),total_order("
            "atomic_ts_order=AtomicTSOrder::reverse_level,"
            "product_ts_order=ProductTSOrder::new_to_old,"
            "atomic_before_product=true)])),"
            "shrink_strategy=shrink_bisimulation(),label_reduction=exact("
            "before_shrinking=true,before_merging=false),max_states=50000,"
            "threshold_before_merge=1)\n}}}");
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink::merge_strategies {

void add_merge_scoring_function_dfp_feature(Registry& registry)
{
    registry.insert_feature_plugin<MergeScoringFunctionDFPFeature>(
        "probfd",
        "merge_and_shrink");
}

} // namespace probfd::cli::merge_and_shrink
