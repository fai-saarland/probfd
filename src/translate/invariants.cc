#include "translate/invariants.h"

#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <unordered_map>
#include <utility>

namespace translate {

std::size_t random_below(std::mt19937& random, std::size_t stop)
{
    assert(0 < stop && stop <= std::size_t{1} << 32);
    if (stop == 1) {
        return 0;
    }
    // Draw as many bits as stop - 1 has until the number is below stop.
    const int bits = std::bit_width(stop - 1);
    for (;;) {
        const std::size_t value =
            static_cast<std::uint32_t>(random()) >> (32 - bits);
        if (value < stop) {
            return value;
        }
    }
}

namespace {

void hash_combine(std::size_t& seed, std::size_t value)
{
    seed ^= value + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
}

std::vector<TermPair>
zip_args(std::span<const Term> left, std::span<const Term> right)
{
    std::vector<TermPair> result;
    const std::size_t size = std::min(left.size(), right.size());
    result.reserve(size);
    for (std::size_t i = 0; i != size; ++i) {
        result.emplace_back(left[i], right[i]);
    }
    return result;
}

/*
  Makes the system solvable only if the conjunction of the literals is
  satisfiable: the equalities
  and inequalities become constraints, and each pair of an atom and a
  negated atom of the same predicate must differ in an argument.
*/
void ensure_conjunction_sat(
    ConstraintSystem& system,
    std::initializer_list<std::span<const InvariantLiteral>> parts)
{
    std::vector<const InvariantLiteral*> pos;
    std::vector<const InvariantLiteral*> neg;
    for (const std::span<const InvariantLiteral> part : parts) {
        for (const InvariantLiteral& literal : part) {
            if (literal.predicate == InvariantLiteral::EQUALITY) {
                assert(literal.args.size() == 2);
                TermPair pair(literal.args[0], literal.args[1]);
                if (literal.negated) {
                    system.add_inequality_disjunction({pair});
                } else {
                    system.add_equality_dnf({{pair}});
                }
            } else {
                (literal.negated ? neg : pos).push_back(&literal);
            }
        }
    }

    for (const InvariantLiteral* posatom : pos) {
        for (const InvariantLiteral* negatom : neg) {
            if (posatom->predicate != negatom->predicate) {
                continue;
            }
            std::vector<TermPair> ineq_parts =
                zip_args(negatom->args, posatom->args);
            if (!ineq_parts.empty()) {
                system.add_inequality_disjunction(std::move(ineq_parts));
            }
        }
    }
}

/*
  Makes the system solvable only if the instantiations of the literals
  differ, ignoring their signs.
*/
void ensure_inequality(
    ConstraintSystem& system,
    const InvariantLiteral& literal1,
    const InvariantLiteral& literal2)
{
    if (literal1.predicate == literal2.predicate && !literal1.args.empty()) {
        system.add_inequality_disjunction(
            zip_args(literal1.args, literal2.args));
    }
}

/*
  All bijections between the preimages and the images of the pairs that map
  each preimage to its image, the permutations of the first pair varying
  slowest.
*/
std::vector<std::vector<std::pair<int, int>>> instantiate_factored_mapping(
    const std::vector<std::pair<std::vector<int>, std::vector<int>>>& pairs)
{
    // The bijections of each pair, in the order of itertools.permutations.
    std::vector<std::vector<std::vector<std::pair<int, int>>>> part_mappings;
    part_mappings.reserve(pairs.size());
    for (const auto& [preimg, img] : pairs) {
        std::vector<std::vector<std::pair<int, int>>>& mappings =
            part_mappings.emplace_back();
        std::vector<std::size_t> indices(img.size());
        for (std::size_t i = 0; i != indices.size(); ++i) {
            indices[i] = i;
        }
        do {
            std::vector<std::pair<int, int>>& mapping = mappings.emplace_back();
            const std::size_t size = std::min(preimg.size(), img.size());
            mapping.reserve(size);
            for (std::size_t i = 0; i != size; ++i) {
                mapping.emplace_back(preimg[i], img[indices[i]]);
            }
        } while (std::ranges::next_permutation(indices).found);
    }

    // The product of the bijections, the last pair varying fastest, as
    // itertools.product.
    std::vector<std::vector<std::pair<int, int>>> result;
    std::vector<std::size_t> choices(part_mappings.size(), 0);
    for (;;) {
        std::vector<std::pair<int, int>>& mapping = result.emplace_back();
        for (std::size_t i = 0; i != choices.size(); ++i) {
            const auto& part = part_mappings[i][choices[i]];
            mapping.insert(mapping.end(), part.begin(), part.end());
        }

        std::size_t position = choices.size();
        for (;;) {
            if (position == 0) {
                return result;
            }
            --position;
            if (++choices[position] != part_mappings[position].size()) {
                break;
            }
            choices[position] = 0;
        }
    }
}

} // namespace

InvariantLiteral InvariantLiteral::negate() const
{
    return {.predicate = predicate, .negated = !negated, .args = args};
}

std::span<const std::size_t> BalanceChecker::get_threats(int predicate) const
{
    const auto index = static_cast<std::size_t>(predicate);
    if (predicate < 0 || index >= predicates_to_add_actions.size()) {
        return {};
    }
    return predicates_to_add_actions[index];
}

int InvariantPart::arity() const
{
    const auto size = static_cast<int>(args.size());
    return omitted_pos == -1 ? size : size - 1;
}

std::vector<std::vector<std::pair<int, int>>> InvariantPart::possible_mappings(
    const InvariantLiteral& own_literal,
    const InvariantLiteral& other_literal) const
{
    int allowed_omissions =
        static_cast<int>(other_literal.args.size()) - arity();
    // There may be at most one counted variable.
    if (allowed_omissions != 0 && allowed_omissions != 1) {
        return {};
    }

    // The invariant parameters of each argument of the own literal.
    std::vector<std::pair<Term, std::vector<int>>>
        ownarg_to_invariant_parameters;
    for (std::size_t pos = 0; pos != args.size(); ++pos) {
        if (static_cast<int>(pos) == omitted_pos) {
            continue;
        }
        const Term value = own_literal.args[pos];
        auto entry = std::ranges::find(
            ownarg_to_invariant_parameters,
            value,
            &std::pair<Term, std::vector<int>>::first);
        if (entry == ownarg_to_invariant_parameters.end()) {
            ownarg_to_invariant_parameters.emplace_back(
                value,
                std::vector<int>{});
            entry = std::prev(ownarg_to_invariant_parameters.end());
        }
        entry->second.push_back(args[pos]);
    }

    // The positions of each argument of the other literal.
    std::vector<std::pair<Term, std::vector<int>>> other_arg_to_pos;
    for (std::size_t pos = 0; pos != other_literal.args.size(); ++pos) {
        const Term arg = other_literal.args[pos];
        auto entry = std::ranges::find(
            other_arg_to_pos,
            arg,
            &std::pair<Term, std::vector<int>>::first);
        if (entry == other_arg_to_pos.end()) {
            other_arg_to_pos.emplace_back(arg, std::vector<int>{});
            entry = std::prev(other_arg_to_pos.end());
        }
        entry->second.push_back(static_cast<int>(pos));
    }

    std::vector<std::pair<std::vector<int>, std::vector<int>>> factored_mapping;
    for (const auto& [key, other_positions] : other_arg_to_pos) {
        const auto entry = std::ranges::find(
            ownarg_to_invariant_parameters,
            key,
            &std::pair<Term, std::vector<int>>::first);
        std::vector<int> inv_params;
        if (entry != ownarg_to_invariant_parameters.end()) {
            inv_params = entry->second;
        }
        const int len_diff = static_cast<int>(inv_params.size()) -
                             static_cast<int>(other_positions.size());
        if (len_diff >= 1 || len_diff <= -2 ||
            (len_diff == -1 && allowed_omissions == 0)) {
            // The literals cannot be mapped with at most one counted
            // variable.
            return {};
        }
        if (len_diff != 0) {
            inv_params.push_back(COUNTED);
            allowed_omissions = 0;
        }
        factored_mapping.emplace_back(other_positions, std::move(inv_params));
    }
    return instantiate_factored_mapping(factored_mapping);
}

std::vector<InvariantPart> InvariantPart::possible_matches(
    const InvariantLiteral& own_literal,
    const InvariantLiteral& other_literal) const
{
    assert(predicate == own_literal.predicate);
    const auto mappings = possible_mappings(own_literal, other_literal);
    std::vector<InvariantPart> result;
    result.reserve(mappings.size());
    for (const auto& mapping : mappings) {
        InvariantPart& part = result.emplace_back(
            other_literal.predicate,
            std::vector<int>(other_literal.args.size(), COUNTED),
            -1);
        for (const auto& [other_pos, inv_var] : mapping) {
            if (inv_var == COUNTED) {
                part.omitted_pos = other_pos;
            } else {
                part.args[static_cast<std::size_t>(other_pos)] = inv_var;
            }
        }
    }
    return result;
}

bool operator==(const InvariantPart& left, const InvariantPart& right)
{
    return left.predicate == right.predicate && left.args == right.args;
}

bool operator<(const InvariantPart& left, const InvariantPart& right)
{
    if (left.predicate != right.predicate) {
        return left.predicate < right.predicate;
    }
    return left.args < right.args;
}

Invariant::Invariant(std::vector<InvariantPart> parts)
    : parts(std::move(parts))
{
    std::sort(this->parts.begin(), this->parts.end());
    assert(
        std::ranges::adjacent_find(
            this->parts,
            {},
            &InvariantPart::predicate) == this->parts.end());
}

const std::vector<InvariantPart>& Invariant::get_parts() const
{
    return parts;
}

const InvariantPart* Invariant::find_part(int predicate) const
{
    const auto part =
        std::ranges::find(parts, predicate, &InvariantPart::predicate);
    return part == parts.end() ? nullptr : &*part;
}

int Invariant::arity() const
{
    return parts.front().arity();
}

bool Invariant::check_balance(
    BalanceChecker& balance_checker,
    const std::function<void(Invariant)>& enqueue_func) const
{
    // The threatening actions, in a stable order.
    std::vector<std::size_t> actions;
    for (const InvariantPart& part : parts) {
        for (const std::size_t action :
             balance_checker.get_threats(part.predicate)) {
            if (!balance_checker.marked[action]) {
                balance_checker.marked[action] = true;
                actions.push_back(action);
            }
        }
    }
    for (const std::size_t action : actions) {
        balance_checker.marked[action] = false;
    }

    while (!actions.empty()) {
        /*
          Draw the next action randomly from those not yet considered, for a
          better expected performance.
        */
        const std::size_t pos =
            random_below(balance_checker.random, actions.size());
        std::swap(actions[pos], actions.back());
        const std::size_t action = actions.back();
        actions.pop_back();
        if (operator_too_heavy(balance_checker.heavy_actions[action])) {
            return false;
        }
        if (operator_unbalanced(
                balance_checker.actions[action],
                enqueue_func)) {
            return false;
        }
    }
    return true;
}

bool operator==(const Invariant& left, const Invariant& right)
{
    return left.parts == right.parts;
}

std::size_t Invariant::get_hash() const
{
    std::size_t seed = parts.size();
    for (const InvariantPart& part : parts) {
        hash_combine(seed, static_cast<std::size_t>(part.predicate));
        for (const int arg : part.args) {
            hash_combine(seed, static_cast<std::size_t>(arg));
        }
    }
    return seed;
}

EqualityConjunction Invariant::get_cover_equivalence_conjunction(
    const InvariantLiteral& literal) const
{
    const InvariantPart* part = find_part(literal.predicate);
    assert(part);
    EqualityConjunction equalities;
    for (std::size_t pos = 0; pos != part->args.size(); ++pos) {
        if (part->args[pos] != COUNTED) {
            equalities.emplace_back(
                Term::parameter(part->args[pos]),
                literal.args[pos]);
        }
    }
    return equalities;
}

void Invariant::ensure_cover(
    ConstraintSystem& system,
    const InvariantLiteral& literal) const
{
    system.add_equality_dnf({get_cover_equivalence_conjunction(literal)});
}

bool Invariant::operator_too_heavy(const InvariantAction& heavy_action) const
{
    std::vector<const InvariantEffect*> add_effects;
    for (const InvariantEffect& effect : heavy_action.effects) {
        if (!effect.literal.negated && find_part(effect.literal.predicate)) {
            add_effects.push_back(&effect);
        }
    }
    if (add_effects.size() <= 1) {
        return false;
    }

    for (std::size_t i = 0; i != add_effects.size(); ++i) {
        for (std::size_t j = i + 1; j != add_effects.size(); ++j) {
            const InvariantEffect& eff1 = *add_effects[i];
            const InvariantEffect& eff2 = *add_effects[j];
            ConstraintSystem system;
            ensure_inequality(system, eff1.literal, eff2.literal);
            ensure_cover(system, eff1.literal);
            ensure_cover(system, eff2.literal);
            const InvariantLiteral negated1 = eff1.literal.negate();
            const InvariantLiteral negated2 = eff2.literal.negate();
            ensure_conjunction_sat(
                system,
                {heavy_action.precondition,
                 eff1.condition,
                 eff2.condition,
                 std::span(&negated1, 1),
                 std::span(&negated2, 1)});
            if (system.is_solvable()) {
                return true;
            }
        }
    }
    return false;
}

bool Invariant::operator_unbalanced(
    const InvariantAction& action,
    const std::function<void(Invariant)>& enqueue_func) const
{
    std::vector<const InvariantEffect*> add_effects;
    std::vector<const InvariantEffect*> del_effects;
    for (const InvariantEffect& effect : action.effects) {
        if (find_part(effect.literal.predicate)) {
            (effect.literal.negated ? del_effects : add_effects)
                .push_back(&effect);
        }
    }
    return std::ranges::any_of(add_effects, [&](const InvariantEffect* effect) {
        return add_effect_unbalanced(
            action,
            *effect,
            del_effects,
            enqueue_func);
    });
}

namespace {

using LiteralsByPredicate =
    std::unordered_map<int, std::vector<InvariantLiteral>>;

/*
  A constraint system that is solvable if the literals imply the deletion
  of the atom of the delete effect and the added and deleted atoms differ.
  Returns nothing if it can never be solvable.
*/
std::optional<ConstraintSystem> balance_system(
    const InvariantEffect& add_effect,
    const InvariantEffect& del_effect,
    const LiteralsByPredicate& literals_by_pred)
{
    ConstraintSystem system;
    const InvariantLiteral negated_literal = del_effect.literal.negate();
    const auto add_possibilities = [&](const InvariantLiteral& literal) {
        // The equality conjunctions under which the literals imply the
        // literal.
        std::vector<EqualityConjunction> possibilities;
        const auto matches = literals_by_pred.find(literal.predicate);
        if (matches != literals_by_pred.end()) {
            for (const InvariantLiteral& match : matches->second) {
                if (match.negated == literal.negated) {
                    possibilities.push_back(zip_args(literal.args, match.args));
                }
            }
        }
        if (possibilities.empty()) {
            return false;
        }
        system.add_equality_dnf(std::move(possibilities));
        return true;
    };
    for (const InvariantLiteral& literal : del_effect.condition) {
        if (!add_possibilities(literal)) {
            return std::nullopt;
        }
    }
    if (!add_possibilities(negated_literal)) {
        return std::nullopt;
    }

    // By the add-after-delete semantics, the atoms must differ to balance.
    ensure_inequality(system, add_effect.literal, del_effect.literal);
    return system;
}

} // namespace

bool Invariant::add_effect_unbalanced(
    const InvariantAction& action,
    const InvariantEffect& add_effect,
    std::span<const InvariantEffect* const> del_effects,
    const std::function<void(Invariant)>& enqueue_func) const
{
    // What must be true for the action to produce the add effect, by
    // predicate.
    LiteralsByPredicate add_effect_produced_by_pred;
    for (const InvariantLiteral& literal : action.precondition) {
        add_effect_produced_by_pred[literal.predicate].push_back(literal);
    }
    for (const InvariantLiteral& literal : add_effect.condition) {
        add_effect_produced_by_pred[literal.predicate].push_back(literal);
    }
    {
        InvariantLiteral negated = add_effect.literal.negate();
        add_effect_produced_by_pred[negated.predicate].push_back(
            std::move(negated));
    }

    const EqualityConjunction add_cover =
        get_cover_equivalence_conjunction(add_effect.literal);

    /*
      A solution must not make parameters of the action or of the add effect
      equal to each other or to a constant unless the threat implies it,
      because the add effect must be balanced in all threatening
      applications of the action.
    */
    std::vector<Term> params = action.parameters;
    params.insert(
        params.end(),
        add_effect.parameters.begin(),
        add_effect.parameters.end());
    ConstraintSystem param_system;
    const std::optional<Representatives> representative =
        Representatives::compute(add_cover);
    // Each class of the cover has at most one term that is no parameter.
    assert(representative);
    for (const Term param : params) {
        if (!representative->get(param).is_object()) {
            param_system.add_not_constant(param);
        }
    }
    for (std::size_t i = 0; i != params.size(); ++i) {
        for (std::size_t j = i + 1; j != params.size(); ++j) {
            if (representative->get(params[i]) !=
                representative->get(params[j])) {
                param_system.add_inequality_disjunction(
                    {TermPair(params[i], params[j])});
            }
        }
    }

    for (const InvariantEffect* del_effect : del_effects) {
        // Whether the delete effect is guaranteed to balance the add effect.
        std::optional<ConstraintSystem> balance = balance_system(
            add_effect,
            *del_effect,
            add_effect_produced_by_pred);
        if (!balance) {
            continue;
        }
        ConstraintSystem system;
        system.add_equality_conjunction(add_cover);
        ensure_cover(system, del_effect->literal);
        system.extend(*balance);
        system.extend(param_system);
        if (system.is_solvable()) {
            return false;
        }
    }

    // The balance check failed, so refine the candidate.
    refine_candidate(add_effect, action, enqueue_func);
    return true;
}

void Invariant::refine_candidate(
    const InvariantEffect& add_effect,
    const InvariantAction& action,
    const std::function<void(Invariant)>& enqueue_func) const
{
    const InvariantPart* part = find_part(add_effect.literal.predicate);
    assert(part);
    for (const InvariantEffect& del_eff : action.effects) {
        if (!del_eff.literal.negated || find_part(del_eff.literal.predicate)) {
            continue;
        }
        for (InvariantPart& match :
             part->possible_matches(add_effect.literal, del_eff.literal)) {
            std::vector<InvariantPart> new_parts = parts;
            new_parts.push_back(std::move(match));
            enqueue_func(Invariant(std::move(new_parts)));
        }
    }
}

} // namespace translate
