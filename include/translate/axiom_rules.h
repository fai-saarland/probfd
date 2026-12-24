#ifndef TRANSLATE_AXIOM_RULES_H
#define TRANSLATE_AXIOM_RULES_H

#include "translate/pddl/actions.h"
#include "translate/pddl/axioms.h"
#include "translate/pddl/conditions.h"

#include <utility>
#include <vector>

namespace translate {

// The result of handle_axioms.
struct HandledAxioms {
    std::vector<pddl::PropositionalAxiom> axioms;

    // The derived atoms that are true initially.
    std::vector<pddl::AtomPtr> axiom_init;

    // The layer of each derived atom.
    std::vector<std::pair<pddl::AtomPtr, int>> axiom_layers;
};

/*
  Keeps the axioms that the operators and the goal need, simplifies them,
  adds axioms for the negations that are needed and computes the layers,
  as handle_axioms in axiom_rules.py. Throws SystemExit if the axioms
  cannot be stratified.
*/
HandledAxioms handle_axioms(
    const std::vector<pddl::PropositionalAction>& operators,
    const std::vector<pddl::PropositionalAxiom>& axioms,
    const std::vector<pddl::LiteralPtr>& goals);

} // namespace translate

#endif
