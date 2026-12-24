#ifndef TRANSLATE_INSTANTIATE_H
#define TRANSLATE_INSTANTIATE_H

#include "translate/pddl/actions.h"
#include "translate/pddl/axioms.h"
#include "translate/pddl/conditions.h"

#include <cstddef>
#include <iosfwd>
#include <string>
#include <utility>
#include <vector>

namespace translate {

namespace pddl {
struct Task;
}

class Model;

// The reachable part of the grounded task, as explore in instantiate.py
// returns it.
struct InstantiatedTask {
    // Whether the goal is reachable in the relaxed task.
    bool relaxed_reachable = false;

    /*
      The reachable atoms of predicates that actions or axioms change, in the
      order of the model. (The Python translator returns a set.)
    */
    std::vector<pddl::AtomPtr> fluent_facts;

    std::vector<pddl::PropositionalAction> actions;

    // The axioms, sorted.
    std::vector<pddl::PropositionalAxiom> axioms;

    /*
      For each action that has reachable instantiations, given by its index
      in the task, the arguments of its parameters in each of them, in the
      order of the model.
    */
    std::vector<std::pair<std::size_t, std::vector<std::vector<std::string>>>>
        reachable_action_parameters;

    /*
      Prints the result as the main function of instantiate.py, with the
      atoms sorted, and the reachable action parameters.
    */
    void dump(std::ostream& out, const pddl::Task& task) const;
};

/*
  Grounds the actions and axioms of the atoms of the model, as instantiate in
  instantiate.py. Throws SystemExit if the cost of an action uses a function
  without a value in the initial state. (The Python translator fails an
  assertion.)
*/
InstantiatedTask instantiate(const pddl::Task& task, const Model& model);

/*
  Computes the reachable part of the normalized task, as explore in
  instantiate.py.
*/
InstantiatedTask explore(const pddl::Task& task);

} // namespace translate

#endif
