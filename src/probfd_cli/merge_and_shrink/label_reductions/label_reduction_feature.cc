#include "probfd_cli/merge_and_shrink/label_reductions/label_reduction_feature.h"

#include "probfd/merge_and_shrink/label_reductions/label_reduction.h"
#include "probfd/merge_and_shrink/label_reductions/label_reduction_factory.h"

#include "downward/utils/logging.h"
#include "downward/utils/markup.h"
#include "downward/utils/rng.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/registry.h"

#include "downward_cli/utils/rng_options.h"

#include <stdexcept>

using namespace std;
using namespace downward;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

using utils::ExitCode;

using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::label_reductions;

namespace {

class DefaultLabelReductionFactory : public LabelReductionFactory {
    bool before_shrinking;
    bool before_merging;
    LabelReductionMethod method;
    LabelReductionSystemOrder system_order;
    std::shared_ptr<downward::utils::RandomNumberGenerator> rng;

public:
    DefaultLabelReductionFactory(
        bool before_shrinking,
        bool before_merging,
        LabelReductionMethod method,
        LabelReductionSystemOrder system_order,
        std::shared_ptr<downward::utils::RandomNumberGenerator> rng)
        : before_shrinking(before_shrinking)
        , before_merging(before_merging)
        , method(method)
        , system_order(system_order)
        , rng(std::move(rng))
    {
        if (!this->before_shrinking && !this->before_merging) {
            throw std::invalid_argument(
                "Please turn on at least one of the options "
                "before_shrinking or before_merging!");
        }
    }

    std::unique_ptr<LabelReduction>
    create_object(const probfd::SharedProbabilisticTask& task) override
    {
        return std::make_unique<LabelReduction>(
            to_refs(task),
            before_shrinking,
            before_merging,
            method,
            system_order,
            *rng);
    }

    void dump_options(utils::LogProxy& log) const override
    {
        if (log.is_at_least_normal()) {
            log.println("Label reduction options:");
            log.println(
                "Before merging: {}",
                before_merging ? "enabled" : "disabled");
            log.println(
                "Before shrinking: {}",
                before_shrinking ? "enabled" : "disabled");
            log.print("Method: ");
            switch (method) {
            case LabelReductionMethod::TWO_TRANSITION_SYSTEMS:
                log.print("two transition systems (which will be merged next)");
                break;
            case LabelReductionMethod::ALL_TRANSITION_SYSTEMS:
                log.print("all transition systems");
                break;
            case LabelReductionMethod::ALL_TRANSITION_SYSTEMS_WITH_FIXPOINT:
                log.print("all transition systems with fixpoint computation");
                break;
            }
            log.println();
            if (method == LabelReductionMethod::ALL_TRANSITION_SYSTEMS ||
                method == LabelReductionMethod::
                              ALL_TRANSITION_SYSTEMS_WITH_FIXPOINT) {
                log.print("System order: ");
                switch (system_order) {
                case LabelReductionSystemOrder::REGULAR:
                    log.print("regular");
                    break;
                case LabelReductionSystemOrder::REVERSE:
                    log.print("reversed");
                    break;
                case LabelReductionSystemOrder::RANDOM:
                    log.print("random");
                    break;
                }
                log.println();
            }
        }
    }
};

class LabelReductionFeature
    : public SharedFunctionFeature<
          LabelReductionFactory,
          construct_shared<
              DefaultLabelReductionFactory,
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
                  "probfd::merge_and_shrink::LabelReductionMethod::all_"
                  "transition_systems_with_fixpoint"),
              Argument(
                  "system_order",
                  "Order of transition systems for the label reduction "
                  "methods that iterate over the set of all transition "
                  "systems. Only useful for the choices "
                  "all_transition_systems and "
                  "all_transition_systems_with_fixpoint for the option "
                  "label_reduction_method.",
                  "probfd::merge_and_shrink::LabelReductionSystemOrder::enum_"
                  "random"),
              downward::cli::utils::get_rng_arguments())
    {
        document_title("Exact generalized label reduction");
        document_synopsis(
            "This class implements the exact generalized label reduction "
            "described in the following paper:" +
            utils::format_conference_reference(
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

namespace probfd::cli::merge_and_shrink::label_reductions {

void add_label_reduction_features(Registry& registry)
{
    auto& category = registry.insert_type_information<LabelReductionFactory>(
        "PLabelReduction");
    category.document_synopsis(
        "This page describes the current single 'option' for "
        "label reduction.");

    registry.insert_feature_plugin<LabelReductionFeature>(
        "probfd",
        "merge_and_shrink");

    registry.insert_enum_information<LabelReductionMethod>(
        {"probfd", "merge_and_shrink", "LabelReductionMethod"},
        {{"two_transition_systems",
          "compute the 'combinable relation' only for the two transition "
          "systems being merged next"},
         {"all_transition_systems",
          "compute the 'combinable relation' for labels once for every "
          "transition system and reduce labels"},
         {"all_transition_systems_with_fixpoint",
          "keep computing the 'combinable relation' for labels iteratively "
          "for all transition systems until no more labels can be reduced"}});

    registry.insert_enum_information<LabelReductionSystemOrder>(
        {"probfd", "merge_and_shrink", "LabelReductionSystemOrder"},
        {{"regular",
          "transition systems are considered in the order given in the planner "
          "input if atomic and in the order of their creation if composite."},
         {"reverse", "inverse of regular"},
         {"enum_random", "random order"}});
}

} // namespace probfd::cli::merge_and_shrink