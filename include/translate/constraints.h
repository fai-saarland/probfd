#ifndef TRANSLATE_CONSTRAINTS_H
#define TRANSLATE_CONSTRAINTS_H

#include <compare>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace translate {

/*
  A term of a constraint: an invariant parameter, given by its number, or a
  variable or an object, given by a number of its name.
*/
struct Term {
    enum class Kind : std::uint8_t { PARAMETER, VARIABLE, OBJECT };

    Kind kind;
    int id;

    static Term parameter(int number)
    {
        return {.kind = Kind::PARAMETER, .id = number};
    }

    static Term variable(int id)
    {
        return {.kind = Kind::VARIABLE, .id = id};
    }

    static Term object(int id)
    {
        return {.kind = Kind::OBJECT, .id = id};
    }

    bool is_object() const
    {
        return kind == Kind::OBJECT;
    }

    friend auto operator<=>(const Term&, const Term&) = default;
};

// An equality or inequality of two terms.
using TermPair = std::pair<Term, Term>;

/*
  A conjunction of equalities x = y.
*/
using EqualityConjunction = std::vector<TermPair>;

/*
  A disjunction of inequalities x != y, which is not empty.
*/
using InequalityDisjunction = std::vector<TermPair>;

/*
  The finest equivalence relation in which the terms of each equality of a
  conjunction are equivalent, with a representative of each class: an
  object if the class has one, otherwise one of its other terms.
*/
class Representatives {
    std::vector<Term> terms;
    std::vector<Term> representatives;

    Representatives() = default;

public:
    /*
      Returns nothing if the equalities are inconsistent, i.e., if two
      different objects are equivalent.
    */
    static std::optional<Representatives>
    compute(std::span<const TermPair> equalities);

    // The representative of the term, or the term if no equality has it.
    Term get(Term term) const;
};

/*
  A conjunction of disjunctions of equality conjunctions, of inequality
  disjunctions and of terms that must not be constants.

  The system is solvable if one can pick an equality conjunction of each
  disjunction such that the finest equivalence relation of all their
  equalities is consistent, separates the two terms of an inequality of
  each inequality disjunction, and has no term that must not be a constant
  in the class of an object.
*/
class ConstraintSystem {
    std::vector<std::vector<EqualityConjunction>> equality_dnfs;
    std::vector<InequalityDisjunction> ineq_disjunctions;
    std::vector<Term> not_constant;

public:
    void add_equality_conjunction(EqualityConjunction eq_conjunction);

    void add_equality_dnf(std::vector<EqualityConjunction> equality_dnf);

    void add_inequality_disjunction(InequalityDisjunction ineq_disj);

    void add_not_constant(Term term);

    void extend(const ConstraintSystem& other);

    bool is_solvable() const;
};

} // namespace translate

#endif
