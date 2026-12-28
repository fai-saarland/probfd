#include "downward_cli/pruning/stubborn_sets_atom_centric_feature.h"

#include "downward_cli/pruning/pruning_method_options.h"

#include "language/bindings/argument.h"
#include "language/bindings/feature.h"
#include "language/plugins/raw_registry.h"

#include "downward/pruning/stubborn_sets_atom_centric.h"

#include "downward/utils/logging.h"
#include "downward/utils/markup.h"

using namespace std;
using namespace downward::utils;
using namespace downward::stubborn_sets_atom_centric;

using namespace downward::cli;

using namespace language;
using namespace language::bindings;
using namespace language::plugins;

namespace {
class StubbornSetsAtomCentricFeature
    : public SharedFunctionFeature<
          downward::PruningMethod,
          construct_shared<
              StubbornSetsAtomCentric,
              downward::utils::Verbosity,
              bool,
              AtomSelectionStrategy>> {
public:
    StubbornSetsAtomCentricFeature()
        : FunctionFeature(
              "atom_centric_stubborn_sets",
              get_pruning_arguments(),
              Argument(
                  "use_sibling_shortcut",
                  "use variable-based marking in addition to atom-based "
                  "marking",
                  "true"),
              Argument(
                  "atom_selection_strategy",
                  "Strategy for selecting unsatisfied atoms from action "
                  "preconditions or "
                  "the goal atoms. All strategies use the fast_downward "
                  "strategy for "
                  "breaking ties.",
                  "downward::stubborn_sets_atom_centric::"
                  "AtomSelectionStrategy::quick_skip"))
    {
        document_title("Atom-centric stubborn sets");
        document_synopsis(
            "Stubborn sets are a state pruning method which computes a subset "
            "of applicable actions in each state such that completeness and "
            "optimality of the overall search is preserved. Previous stubborn "
            "set "
            "implementations mainly track information about actions. In "
            "contrast, "
            "this implementation focuses on atomic propositions (atoms), which "
            "often speeds up the computation on IPC benchmarks. For details, "
            "see" +
            format_conference_reference(
                {"Gabriele Roeger",
                 "Malte Helmert",
                 "Jendrik Seipp",
                 "Silvan Sievers"},
                "An Atom-Centric Perspective on Stubborn Sets",
                "https://ai.dmi.unibas.ch/papers/roeger-et-al-socs2020.pdf",
                "Proceedings of the 13th Annual Symposium on Combinatorial "
                "Search "
                "(SoCS 2020)",
                "57-65",
                "AAAI Press",
                "2020"));
        document_pruning_notes(*this);
    }
};
} // namespace

namespace downward::cli::pruning {

void add_stubborn_sets_atom_centric_feature(RawRegistry& raw_registry)
{
    raw_registry.insert_feature_plugin<StubbornSetsAtomCentricFeature>(
        "downward",
        "pruning");
    raw_registry.insert_enum_information<AtomSelectionStrategy>(
        {"downward", "stubborn_sets_atom_centric", "AtomSelectionStrategy"},
        {{"fast_downward",
          "select the atom (v, d) with the variable v that comes first in the "
          "Fast "
          "Downward variable ordering (which is based on the causal graph)"},
         {"quick_skip",
          "if possible, select an unsatisfied atom whose producers are already "
          "marked"},
         {"static_small",
          "select the atom achieved by the fewest number of actions"},
         {"dynamic_small",
          "select the atom achieved by the fewest number of actions that are "
          "not "
          "yet part of the stubborn set"}});
}

} // namespace downward::cli::pruning
