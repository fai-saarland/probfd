#ifndef TRANSLATE_INVARIANTS_H
#define TRANSLATE_INVARIANTS_H

#include "translate/constraints.h"

#include <cstddef>
#include <functional>
#include <random>
#include <span>
#include <vector>

namespace translate {

// The argument of an invariant part at its counted position.
constexpr int COUNTED = -1;

/*
  A literal of an action for the invariant analysis: its predicate is given
  by its number and its arguments are variables or objects.
*/
struct InvariantLiteral {
    // The number of the equality predicate '='.
    static constexpr int EQUALITY = -1;

    int predicate;
    bool negated;
    std::vector<Term> args;

    InvariantLiteral negate() const;
};

// An effect of an action for the invariant analysis.
struct InvariantEffect {
    std::vector<Term> parameters;

    // The literals of the condition.
    std::vector<InvariantLiteral> condition;

    InvariantLiteral literal;
};

// An action for the invariant analysis.
struct InvariantAction {
    std::vector<Term> parameters;

    // The literals of the precondition.
    std::vector<InvariantLiteral> precondition;

    std::vector<InvariantEffect> effects;
};

/*
  A uniformly random number below stop, which must be positive. It depends
  only on the numbers of the generator, which the standard fixes, so it is
  the same on all platforms.
*/
std::size_t random_below(std::mt19937& random, std::size_t stop);

/*
  The actions whose effects can threaten invariants.
*/
struct BalanceChecker {
    std::vector<InvariantAction> actions;

    /*
      The actions with a copy of each universal effect, whose quantified
      variables have other names.
    */
    std::vector<InvariantAction> heavy_actions;

    // The actions that add atoms of each predicate, by number.
    std::vector<std::vector<std::size_t>> predicates_to_add_actions;

    std::mt19937 random{314159};

    // Marks of the actions while an invariant is checked.
    std::vector<bool> marked;

    std::span<const std::size_t> get_threats(int predicate) const;
};

/*
  A part of an invariant: a predicate whose arguments are the invariant
  parameters 0, 1, ... and possibly COUNTED at one position. The counted
  position does not take part in comparisons, because the arguments imply it.
*/
struct InvariantPart {
    int predicate;
    std::vector<int> args;

    // The position of COUNTED in the arguments, or -1 if there is none.
    int omitted_pos = -1;

    int arity() const;

    /*
      The parts with the predicate of the other literal that can balance an
      add effect on the own literal if the other literal is deleted, in the
      order of possible_mappings.
    */
    std::vector<InvariantPart> possible_matches(
        const InvariantLiteral& own_literal,
        const InvariantLiteral& other_literal) const;

    friend bool
    operator==(const InvariantPart& left, const InvariantPart& right);

    // Orders parts by predicate and then by arguments.
    friend bool
    operator<(const InvariantPart& left, const InvariantPart& right);

private:
    std::vector<std::vector<std::pair<int, int>>> possible_mappings(
        const InvariantLiteral& own_literal,
        const InvariantLiteral& other_literal) const;
};

/*
  An invariant: for all values of its parameters, at most one atom of its
  parts holds, where the counted arguments can have any value.
*/
class Invariant {
    // The parts, sorted. Their predicates differ.
    std::vector<InvariantPart> parts;

public:
    explicit Invariant(std::vector<InvariantPart> parts);

    const std::vector<InvariantPart>& get_parts() const;

    // The part of the predicate, or nullptr if there is none.
    const InvariantPart* find_part(int predicate) const;

    int arity() const;

    /*
      Whether no action can violate the invariant. If an add effect is not
      balanced by a delete effect, passes the refined candidates to the
      enqueue function.
    */
    bool check_balance(
        BalanceChecker& balance_checker,
        const std::function<void(Invariant)>& enqueue_func) const;

    friend bool operator==(const Invariant& left, const Invariant& right);

    std::size_t get_hash() const;

private:
    EqualityConjunction
    get_cover_equivalence_conjunction(const InvariantLiteral& literal) const;

    void ensure_cover(ConstraintSystem& system, const InvariantLiteral& literal)
        const;

    bool operator_too_heavy(const InvariantAction& heavy_action) const;

    bool operator_unbalanced(
        const InvariantAction& action,
        const std::function<void(Invariant)>& enqueue_func) const;

    bool add_effect_unbalanced(
        const InvariantAction& action,
        const InvariantEffect& add_effect,
        std::span<const InvariantEffect* const> del_effects,
        const std::function<void(Invariant)>& enqueue_func) const;

    void refine_candidate(
        const InvariantEffect& add_effect,
        const InvariantAction& action,
        const std::function<void(Invariant)>& enqueue_func) const;
};

struct InvariantHash {
    std::size_t operator()(const Invariant& invariant) const
    {
        return invariant.get_hash();
    }
};

} // namespace translate

#endif
