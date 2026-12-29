#include "probfd_cli/merge_and_shrink/merge_strategies/merge_scoring_function_factory_total_order.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "downward_cli/utils/rng_options.h"

#include "probfd/merge_and_shrink/merge_strategies/merge_scoring_function_factory_total_order.h"

#include "probfd/merge_and_shrink/factored_transition_system.h"
#include "probfd/merge_and_shrink/transition_system.h"

#include "downward/utils/log_proxy.h"
#include "downward/utils/markup.h"
#include "downward/utils/rng_options.h"

using namespace std;
using namespace downward;
using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::merge_strategies;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class MergeScoringFunctionTotalOrderFeature
    : public SharedFunctionFeature<
          MergeScoringFunctionFactory,
          construct_shared<
              MergeScoringFunctionFactoryTotalOrder,
              AtomicTSOrder,
              ProductTSOrder,
              bool,
              std::shared_ptr<downward::utils::RandomNumberGenerator>>> {
public:
    MergeScoringFunctionTotalOrderFeature()
        : FunctionFeature(
              "total_order",
              Argument(
                  "atomic_ts_order",
                  "The order in which atomic transition systems are considered "
                  "when "
                  "considering pairs of potential merges.",
                  "probfd::merge_and_shrink::AtomicTSOrder::reverse_level"),
              Argument(
                  "product_ts_order",
                  "The order in which product transition systems are "
                  "considered when "
                  "considering pairs of potential merges.",
                  "probfd::merge_and_shrink::ProductTSOrder::new_to_old"),
              Argument(
                  "atomic_before_product",
                  "Consider atomic transition systems before composite ones "
                  "iff "
                  "true.",
                  "false"),
              downward::cli::utils::get_rng_arguments())
    {
        document_title("Total order");
        document_synopsis(
            "This scoring function computes a total order on the merge "
            "candidates, "
            "based on the specified options. The score for each merge "
            "candidate "
            "correponds to its position in the order. This scoring function is "
            "mainly intended as tie-breaking, and has been introduced in the "
            "following paper:" +
            utils::format_conference_reference(
                {"Silvan Sievers", "Martin Wehrle", "Malte Helmert"},
                "An Analysis of Merge Strategies for Merge-and-Shrink "
                "Heuristics",
                "https://ai.dmi.unibas.ch/papers/sievers-et-al-icaps2016.pdf",
                "Proceedings of the 26th International Conference on Automated "
                "Planning and Scheduling (ICAPS 2016)",
                "294-298",
                "AAAI Press",
                "2016") +
            "Furthermore, using the atomic_ts_order option, this scoring "
            "function, "
            "if used alone in a score based filtering merge selector, can be "
            "used "
            "to emulate the corresponding (precomputed) linear merge "
            "strategies "
            "reverse level/level (independently of the other options).");
    }
};
} // namespace

namespace probfd::cli::merge_and_shrink::merge_strategies {

void add_merge_scoring_function_total_order_feature(Registry& registry)
{
    registry.insert_feature_plugin<MergeScoringFunctionTotalOrderFeature>(
        "probfd",
        "merge_and_shrink");

    registry.insert_enum_information<AtomicTSOrder>(
        {"probfd", "merge_and_shrink", "AtomicTSOrder"},
        {{"reverse_level", "the variable order of Fast Downward"},
         {"level", "opposite of reverse_level"},
         {"enum_random", "a randomized order"}});

    registry.insert_enum_information<ProductTSOrder>(
        {"probfd", "merge_and_shrink", "ProductTSOrder"},
        {{"old_to_new",
          "consider composite transition systems from oldest to most recent"},
         {"new_to_old", "opposite of old_to_new"},
         {"enum_random", "a randomized order"}});
}

} // namespace probfd::cli::merge_and_shrink
