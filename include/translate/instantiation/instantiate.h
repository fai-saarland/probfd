#ifndef TRANSLATE_INSTANTIATION_INSTANTIATE_H
#define TRANSLATE_INSTANTIATION_INSTANTIATE_H

#include "translate/pddl/actions.h"
#include "translate/pddl/axioms.h"
#include "translate/pddl/conditions.h"

#include <cstddef>
#include <iosfwd>
#include <string>
#include <utility>
#include <vector>

namespace translate::pddl {
struct Task;
}

namespace translate::instantiation {

class Model;

// The reachable part of the grounded task.
struct InstantiatedTask {
    // Whether the goal is reachable in the relaxed task.
    bool relaxed_reachable = false;

    /*
      The reachable atoms of predicates that actions or axioms change, in the
      order of the model.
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
      Prints the relaxed reachability, the sorted atoms, actions and axioms
      and the reachable action parameters.
    */
    void dump(std::ostream& out, const pddl::Task& task) const;
};

/*
  Grounds the actions and axioms of the atoms of the model. Throws
  common::SystemExit if the cost of an action uses a function without a value in
  the initial state.
*/
InstantiatedTask instantiate(const pddl::Task& task, const Model& model);

/*
  Computes the reachable part of the normalized task.
*/
InstantiatedTask explore(const pddl::Task& task);

} // namespace translate::instantiation

#endif
