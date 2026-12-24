#include "translate/constraints.h"

#include <algorithm>
#include <cassert>

namespace translate {

std::optional<Representatives>
Representatives::compute(std::span<const TermPair> equalities)
{
    Representatives result;
    std::vector<std::size_t> parents;

    const auto find_index = [&](Term term) {
        const auto position = std::ranges::find(result.terms, term);
        if (position != result.terms.end()) {
            return static_cast<std::size_t>(position - result.terms.begin());
        }
        result.terms.push_back(term);
        parents.push_back(parents.size());
        return parents.size() - 1;
    };

    const auto find_root = [&](std::size_t index) {
        while (parents[index] != index) {
            parents[index] = parents[parents[index]];
            index = parents[index];
        }
        return index;
    };

    for (const auto& [left, right] : equalities) {
        const std::size_t left_root = find_root(find_index(left));
        const std::size_t right_root = find_root(find_index(right));
        parents[right_root] = left_root;
    }

    // The representative of each root: its object, if the class has one.
    std::vector<std::optional<Term>> root_objects(result.terms.size());
    for (std::size_t i = 0; i != result.terms.size(); ++i) {
        const Term term = result.terms[i];
        if (!term.is_object()) {
            continue;
        }
        std::optional<Term>& object = root_objects[find_root(i)];
        if (object && *object != term) {
            return std::nullopt;
        }
        object = term;
    }

    result.representatives.reserve(result.terms.size());
    for (std::size_t i = 0; i != result.terms.size(); ++i) {
        const std::size_t root = find_root(i);
        result.representatives.push_back(
            root_objects[root].value_or(result.terms[root]));
    }
    return result;
}

Term Representatives::get(Term term) const
{
    const auto position = std::ranges::find(terms, term);
    if (position == terms.end()) {
        return term;
    }
    return representatives[static_cast<std::size_t>(position - terms.begin())];
}

void ConstraintSystem::add_equality_conjunction(
    EqualityConjunction eq_conjunction)
{
    std::vector<EqualityConjunction> equality_dnf;
    equality_dnf.push_back(std::move(eq_conjunction));
    add_equality_dnf(std::move(equality_dnf));
}

void ConstraintSystem::add_equality_dnf(
    std::vector<EqualityConjunction> equality_dnf)
{
    equality_dnfs.push_back(std::move(equality_dnf));
}

void ConstraintSystem::add_inequality_disjunction(
    InequalityDisjunction ineq_disj)
{
    assert(!ineq_disj.empty());
    ineq_disjunctions.push_back(std::move(ineq_disj));
}

void ConstraintSystem::add_not_constant(Term term)
{
    not_constant.push_back(term);
}

void ConstraintSystem::extend(const ConstraintSystem& other)
{
    equality_dnfs.insert(
        equality_dnfs.end(),
        other.equality_dnfs.begin(),
        other.equality_dnfs.end());
    ineq_disjunctions.insert(
        ineq_disjunctions.end(),
        other.ineq_disjunctions.begin(),
        other.ineq_disjunctions.end());
    not_constant.insert(
        not_constant.end(),
        other.not_constant.begin(),
        other.not_constant.end());
}

bool ConstraintSystem::is_solvable() const
{
    if (std::ranges::any_of(equality_dnfs, [](const auto& equality_dnf) {
            return equality_dnf.empty();
        })) {
        return false;
    }

    // Try each choice of an equality conjunction of each disjunction, as
    // itertools.product.
    std::vector<std::size_t> choices(equality_dnfs.size(), 0);
    EqualityConjunction combined;
    for (;;) {
        combined.clear();
        for (std::size_t i = 0; i != choices.size(); ++i) {
            const EqualityConjunction& part = equality_dnfs[i][choices[i]];
            combined.insert(combined.end(), part.begin(), part.end());
        }

        const std::optional<Representatives> representatives =
            Representatives::compute(combined);
        if (representatives &&
            std::ranges::none_of(
                not_constant,
                [&](Term term) {
                    return representatives->get(term).is_object();
                }) &&
            std::ranges::all_of(
                ineq_disjunctions,
                [&](const InequalityDisjunction& ineq_disj) {
                    return std::ranges::any_of(
                        ineq_disj,
                        [&](const TermPair& inequality) {
                            return representatives->get(inequality.first) !=
                                   representatives->get(inequality.second);
                        });
                })) {
            return true;
        }

        std::size_t position = choices.size();
        for (;;) {
            if (position == 0) {
                return false;
            }
            --position;
            if (++choices[position] != equality_dnfs[position].size()) {
                break;
            }
            choices[position] = 0;
        }
    }
}

} // namespace translate
