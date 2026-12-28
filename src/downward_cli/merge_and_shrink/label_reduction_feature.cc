#include "downward_cli/merge_and_shrink/label_reduction_feature.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward_cli/utils/rng_options.h"

#include "downward/merge_and_shrink/factored_transition_system.h"
#include "downward/merge_and_shrink/label_reduction.h"
#include "downward/merge_and_shrink/labels.h"
#include "downward/merge_and_shrink/transition_system.h"

#include "downward/utils/markup.h"
#include "downward/utils/rng_options.h"

using namespace std;
using namespace downward::utils;
using namespace downward::merge_and_shrink;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using downward::cli::utils::get_rng_arguments;
using downward::cli::utils::RNGArgs;

namespace {
class LabelReductionFeature
    : public SharedFunctionFeature<
          LabelReduction,
          construct_shared<
              LabelReduction,
              bool,
              bool,
              LabelReductionMethod,
              LabelReductionSystemOrder,
              std::shared_ptr<downward::utils::RandomNumberGenerator>>> {
public:
    LabelReductionFeature()
        : FunctionFeature(
              "exact",
              Argument(
                  "before_shrinking",
                  "apply label reduction before shrinking"),
              Argument(
                  "before_merging",
                  "apply label reduction before merging"),
              Argument(
                  "method",
                  "Label reduction method. See the AAAI14 paper by "
                  "Sievers et al. for explanation of the default label "
                  "reduction method and the 'combinable relation' ."
                  "Also note that you must set at least one of the "
                  "options reduce_labels_before_shrinking or "
                  "reduce_labels_before_merging in order to use "
                  "the chosen label reduction configuration.",
                  "downward::merge_and_shrink::LabelReductionMethod::all_"
                  "transition_"
                  "systems_with_fixpoint"),
              Argument(
                  "system_order",
                  "Order of transition systems for the label reduction "
                  "methods that iterate over the set of all transition "
                  "systems. Only useful for the choices "
                  "all_transition_systems and "
                  "all_transition_systems_with_fixpoint for the option "
                  "label_reduction_method.",
                  "downward::merge_and_shrink::LabelReductionSystemOrder::enum_"
                  "random"),
              get_rng_arguments())
    {
        document_title("Exact generalized label reduction");
        document_synopsis(
            "This class implements the exact generalized label reduction "
            "described in the following paper:" +
            format_conference_reference(
                {"Silvan Sievers", "Martin Wehrle", "Malte Helmert"},
                "Generalized Label Reduction for Merge-and-Shrink Heuristics",
                "https://ai.dmi.unibas.ch/papers/sievers-et-al-aaai2014.pdf",
                "Proceedings of the 28th AAAI Conference on Artificial"
                " Intelligence (AAAI 2014)",
                "2358-2366",
                "AAAI Press",
                "2014"));

        // Add random_seed option.
    }
};
} // namespace

namespace downward::cli::merge_and_shrink {

void add_label_reduction_features(RawRegistry& raw_registry)
{
    auto& category =
        raw_registry.insert_type_information<LabelReduction>("LabelReduction");
    category.document_synopsis(
        "This page describes the current single 'option' for "
        "label reduction.");

    raw_registry.insert_feature_plugin<LabelReductionFeature>(
        "downward",
        "merge_and_shrink");

    raw_registry.insert_enum_information<LabelReductionMethod>(
        {"downward", "merge_and_shrink", "LabelReductionMethod"},
        {{"two_transition_systems",
          "compute the 'combinable relation' only for the two transition "
          "systems being merged next"},
         {"all_transition_systems",
          "compute the 'combinable relation' for labels once for every "
          "transition system and reduce labels"},
         {"all_transition_systems_with_fixpoint",
          "keep computing the 'combinable relation' for labels iteratively "
          "for all transition systems until no more labels can be reduced"}});

    raw_registry.insert_enum_information<LabelReductionSystemOrder>(
        {"downward", "merge_and_shrink", "LabelReductionSystemOrder"},
        {{"regular",
          "transition systems are considered in the order given in the planner "
          "input if atomic and in the order of their creation if composite."},
         {"reverse", "inverse of regular"},
         {"enum_random", "random order"}});
}

} // namespace downward::cli::merge_and_shrink
