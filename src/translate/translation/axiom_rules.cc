#include "translate/translation/axiom_rules.h"

#include "translate/common/sccs.h"
#include "translate/common/system_exit.h"
#include "translate/common/timers.h"

#include <algorithm>
#include <cassert>
#include <iterator>
#include <set>
#include <tuple>
#include <unordered_map>
#include <unordered_set>

namespace translate::translation {

namespace {

using pddl::LiteralPtr;
using pddl::PropositionalAxiom;

struct LiteralHash {
    std::size_t operator()(const LiteralPtr& literal) const
    {
        return literal->get_hash();
    }
};

struct LiteralEqual {
    bool operator()(const LiteralPtr& left, const LiteralPtr& right) const
    {
        return *left == *right;
    }
};

using LiteralSet = std::unordered_set<LiteralPtr, LiteralHash, LiteralEqual>;

template <typename T>
using LiteralMap = std::unordered_map<LiteralPtr, T, LiteralHash, LiteralEqual>;

// The axioms of each derived atom, in the order of the axioms.
struct AxiomsByAtom {
    std::vector<LiteralPtr> atoms;
    LiteralMap<std::vector<PropositionalAxiom>> axioms;
};

AxiomsByAtom get_axioms_by_atom(const std::vector<PropositionalAxiom>& axioms)
{
    AxiomsByAtom result;
    for (const PropositionalAxiom& axiom : axioms) {
        const auto [entry, inserted] = result.axioms.try_emplace(axiom.effect);
        if (inserted) {
            result.atoms.push_back(axiom.effect);
        }
        entry->second.push_back(axiom);
    }
    return result;
}

// The derived literals that the operators, the goal and their axioms need.
LiteralSet compute_necessary_axiom_literals(
    const AxiomsByAtom& axioms_by_atom,
    const std::vector<pddl::PropositionalAction>& operators,
    const std::vector<LiteralPtr>& goal)
{
    LiteralSet necessary_literals;
    std::vector<LiteralPtr> queue;

    const auto register_literals = [&](const std::vector<LiteralPtr>& literals,
                                       bool negated) {
        for (LiteralPtr literal : literals) {
            // Whether this is an axiom literal.
            if (!axioms_by_atom.axioms.contains(literal->positive())) {
                continue;
            }
            if (negated) {
                literal = literal->negate_literal();
            }
            if (necessary_literals.insert(literal).second) {
                queue.push_back(literal);
            }
        }
    };

    // Initialize the queue with the axioms of the goal and the operators.
    register_literals(goal, false);
    for (const pddl::PropositionalAction& op : operators) {
        register_literals(op.precondition, false);
        for (const auto& strips_outcome : op.strips_outcomes) {
            for (const auto& [condition, effect] : strips_outcome.add_effects) {
                register_literals(condition, false);
            }
            for (const auto& [condition, effect] : strips_outcome.del_effects) {
                register_literals(condition, true);
            }
        }
    }

    while (!queue.empty()) {
        const LiteralPtr literal = std::move(queue.back());
        queue.pop_back();
        for (const PropositionalAxiom& axiom :
             axioms_by_atom.axioms.at(literal->positive())) {
            register_literals(axiom.condition, literal->is_negated());
        }
    }
    return necessary_literals;
}

/*
  The derived atoms that are only needed negatively. They are true
  initially; the others are false, which the closed world assumption
  leaves implicit.
*/
LiteralSet get_axiom_init(
    const AxiomsByAtom& axioms_by_atom,
    const LiteralSet& necessary_literals)
{
    LiteralSet result;
    for (const LiteralPtr& atom : axioms_by_atom.atoms) {
        if (!necessary_literals.contains(atom) &&
            necessary_literals.contains(atom->negate_literal())) {
            result.insert(atom);
        }
    }
    return result;
}

/*
  Removes duplicate axioms, duplicates within axioms and dominated axioms.
*/
std::vector<PropositionalAxiom> simplify(std::vector<PropositionalAxiom> axioms)
{
    // Remove duplicates from the axiom conditions.
    for (PropositionalAxiom& axiom : axioms) {
        std::ranges::stable_sort(
            axiom.condition,
            [](const LiteralPtr& left, const LiteralPtr& right) {
                return *left < *right;
            });
        const auto [first, last] = std::ranges::unique(
            axiom.condition,
            [](const LiteralPtr& left, const LiteralPtr& right) {
                return *left == *right;
            });
        axiom.condition.erase(first, last);
    }

    // Remove dominated axioms.
    std::vector<bool> axioms_to_skip(axioms.size(), false);
    LiteralMap<std::set<std::size_t>> axioms_by_literal;
    for (std::size_t i = 0; i != axioms.size(); ++i) {
        const PropositionalAxiom& axiom = axioms[i];
        if (std::ranges::any_of(axiom.condition, [&](const LiteralPtr& l) {
                return *l == *axiom.effect;
            })) {
            axioms_to_skip[i] = true;
        } else {
            for (const LiteralPtr& literal : axiom.condition) {
                axioms_by_literal[literal].insert(i);
            }
        }
    }

    for (std::size_t i = 0; i != axioms.size(); ++i) {
        if (axioms_to_skip[i]) {
            // Required to keep one of multiple identical axioms.
            continue;
        }
        const PropositionalAxiom& axiom = axioms[i];
        if (axiom.condition.empty()) {
            // An empty condition dominates everything.
            return {axiom};
        }
        // The axioms whose conditions have all literals of this one.
        std::set<std::size_t> dominated_axioms =
            axioms_by_literal.at(axiom.condition.front());
        for (std::size_t j = 1; j != axiom.condition.size(); ++j) {
            const std::set<std::size_t>& other =
                axioms_by_literal.at(axiom.condition[j]);
            std::erase_if(dominated_axioms, [&](std::size_t index) {
                return !other.contains(index);
            });
        }
        for (const std::size_t dominated_axiom : dominated_axioms) {
            if (dominated_axiom != i) {
                axioms_to_skip[dominated_axiom] = true;
            }
        }
    }

    std::vector<PropositionalAxiom> result;
    for (std::size_t i = 0; i != axioms.size(); ++i) {
        if (!axioms_to_skip[i]) {
            result.push_back(std::move(axioms[i]));
        }
    }
    return result;
}

// The axioms of the negation of the derived atom of the axioms.
std::vector<PropositionalAxiom>
negate(const std::vector<PropositionalAxiom>& axioms)
{
    assert(!axioms.empty());
    std::vector<PropositionalAxiom> result{
        PropositionalAxiom{.name = axioms.front().name,
                           .condition = {},
                           .effect = axioms.front().effect->negate_literal()}};
    for (const PropositionalAxiom& axiom : axioms) {
        const std::vector<LiteralPtr>& condition = axiom.condition;
        if (condition.empty()) {
            /*
              The derived fact is triggered with an empty condition, so it
              is always true and its negation is always false.
            */
            return {};
        }
        if (condition.size() == 1) {
            const LiteralPtr new_literal = condition.front()->negate_literal();
            for (PropositionalAxiom& result_axiom : result) {
                result_axiom.condition.push_back(new_literal);
            }
        } else {
            std::vector<PropositionalAxiom> new_result;
            new_result.reserve(condition.size() * result.size());
            for (const LiteralPtr& literal : condition) {
                const LiteralPtr negated = literal->negate_literal();
                for (const PropositionalAxiom& result_axiom : result) {
                    PropositionalAxiom& new_axiom =
                        new_result.emplace_back(result_axiom);
                    new_axiom.condition.push_back(negated);
                }
            }
            result = std::move(new_result);
        }
    }
    return simplify(std::move(result));
}

// The layer of each derived atom.
std::vector<std::pair<pddl::AtomPtr, int>> compute_axiom_layers(
    const std::vector<PropositionalAxiom>& axioms,
    const LiteralSet& axiom_init)
{
    // The atoms of the derived variables, numbered.
    std::vector<pddl::AtomPtr> derived_atoms;
    LiteralMap<int> atom_ids;
    for (const PropositionalAxiom& axiom : axioms) {
        pddl::AtomPtr head_atom = axiom.effect->positive();
        if (atom_ids
                .try_emplace(head_atom, static_cast<int>(derived_atoms.size()))
                .second) {
            derived_atoms.push_back(std::move(head_atom));
        }
    }

    /*
      The dependencies: u depends on v if an axiom with u in the head has v
      in the body, with weight 1 if v occurs with its value of negation by
      failure, and 0 otherwise. Each constraint is layer(u) >= layer(v) +
      weight.
    */
    std::vector<std::vector<int>> depends_on(derived_atoms.size());
    std::set<std::tuple<int, int, int>> weighted_depends_on;
    for (const PropositionalAxiom& axiom : axioms) {
        const bool effect_in_init = axiom_init.contains(axiom.effect);
        if (effect_in_init ||
            (axiom.effect->is_negated() &&
             !axiom_init.contains(axiom.effect->positive()))) {
            /*
              Skip axioms whose head is the negation-by-failure value. They
              are redundant.
            */
            continue;
        }
        const int u = atom_ids.at(axiom.effect->positive());
        for (const LiteralPtr& condition : axiom.condition) {
            const pddl::AtomPtr v_atom = condition->positive();
            const auto v = atom_ids.find(v_atom);
            if (v == atom_ids.end()) {
                continue;
            }
            const bool v_polarity = !condition->is_negated();
            const bool v_init_polarity = axiom_init.contains(v_atom);
            depends_on[static_cast<std::size_t>(u)].push_back(v->second);
            weighted_depends_on.emplace(
                u,
                v->second,
                v_polarity == v_init_polarity ? 1 : 0);
        }
    }

    // The SCCs of the dependencies, in topological order.
    const std::vector<std::vector<int>> atom_sccs =
        common::get_sccs_adjacency_list(depends_on);
    std::vector<std::size_t> atom_to_scc_id(derived_atoms.size());
    for (std::size_t scc_id = 0; scc_id != atom_sccs.size(); ++scc_id) {
        for (const int atom : atom_sccs[scc_id]) {
            atom_to_scc_id[static_cast<std::size_t>(atom)] = scc_id;
        }
    }

    /*
      The weighted dependencies between the SCCs, without self-loops. A
      self-loop of weight 1 means that the axioms are not stratifiable.
    */
    std::vector<std::unordered_map<std::size_t, int>> scc_weighted_depends_on(
        atom_sccs.size());
    for (const auto& [u, v, weight] : weighted_depends_on) {
        const std::size_t scc_u_id =
            atom_to_scc_id[static_cast<std::size_t>(u)];
        const std::size_t scc_v_id =
            atom_to_scc_id[static_cast<std::size_t>(v)];
        if (scc_u_id == scc_v_id) {
            if (weight == 1) {
                throw common::SystemExit(
                    "Cyclic dependencies in axioms; cannot stratify.");
            }
        } else {
            const auto [entry, inserted] =
                scc_weighted_depends_on[scc_u_id].try_emplace(scc_v_id, weight);
            if (!inserted) {
                entry->second = std::max(entry->second, weight);
            }
        }
    }

    // The layer of an SCC is the longest weighted path to a sink.
    std::vector<int> scc_id_to_layer(atom_sccs.size(), 0);
    for (std::size_t i = atom_sccs.size(); i-- != 0;) {
        int layer = 0;
        for (const auto& [succ_scc_id, weight] : scc_weighted_depends_on[i]) {
            layer = std::max(layer, scc_id_to_layer[succ_scc_id] + weight);
        }
        scc_id_to_layer[i] = layer;
    }

    std::vector<std::pair<pddl::AtomPtr, int>> layers;
    layers.reserve(derived_atoms.size());
    for (std::size_t scc_id = 0; scc_id != atom_sccs.size(); ++scc_id) {
        for (const int atom : atom_sccs[scc_id]) {
            layers.emplace_back(
                derived_atoms[static_cast<std::size_t>(atom)],
                scc_id_to_layer[scc_id]);
        }
    }
    return layers;
}

} // namespace

HandledAxioms handle_axioms(
    const std::vector<pddl::PropositionalAction>& operators,
    const std::vector<PropositionalAxiom>& axioms,
    const std::vector<LiteralPtr>& goals)
{
    AxiomsByAtom axioms_by_atom = get_axioms_by_atom(axioms);
    const LiteralSet axiom_literals =
        compute_necessary_axiom_literals(axioms_by_atom, operators, goals);
    const LiteralSet axiom_init =
        get_axiom_init(axioms_by_atom, axiom_literals);

    {
        const common::Timing timing("Simplifying axioms");
        LiteralSet necessary_atoms;
        for (const LiteralPtr& literal : axiom_literals) {
            necessary_atoms.insert(literal->positive());
        }
        for (const LiteralPtr& atom : necessary_atoms) {
            std::vector<PropositionalAxiom>& atom_axioms =
                axioms_by_atom.axioms.at(atom);
            atom_axioms = simplify(std::move(atom_axioms));
        }
    }

    // The axioms of the necessary literals, negated ones included.
    HandledAxioms result;
    for (const LiteralPtr& literal : axiom_literals) {
        if (literal->is_negated()) {
            std::vector<PropositionalAxiom> negated =
                negate(axioms_by_atom.axioms.at(literal->positive()));
            std::ranges::move(negated, std::back_inserter(result.axioms));
        } else {
            const std::vector<PropositionalAxiom>& atom_axioms =
                axioms_by_atom.axioms.at(literal);
            result.axioms.insert(
                result.axioms.end(),
                atom_axioms.begin(),
                atom_axioms.end());
        }
    }

    result.axiom_layers = compute_axiom_layers(result.axioms, axiom_init);
    for (const LiteralPtr& atom : axiom_init) {
        result.axiom_init.push_back(atom->positive());
    }
    return result;
}

} // namespace translate::translation
