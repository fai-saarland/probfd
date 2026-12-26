#include "translate/pddl/actions.h"

#include <algorithm>
#include <cassert>
#include <format>
#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>

using namespace std::string_view_literals;

namespace translate::pddl {

Action::Action(
    std::string name,
    std::vector<TypedObject> parameters,
    int num_external_parameters,
    ConditionPtr precondition,
    std::vector<Outcome> outcomes,
    std::optional<Increase> weight)
    : name(std::move(name))
    , parameters(std::move(parameters))
    , num_external_parameters(num_external_parameters)
    , precondition(std::move(precondition))
    , outcomes(std::move(outcomes))
    , weight(std::move(weight))
{
    assert(
        0 <= num_external_parameters &&
        num_external_parameters <= static_cast<int>(this->parameters.size()));
    uniquify_variables();
}

void Action::dump(std::ostream& out) const
{
    out << std::format(
        "{}({})\n",
        name,
        parameters | std::views::transform(&TypedObject::to_string) |
            std::views::join_with(", "sv) | std::ranges::to<std::string>());
    out << "Precondition:\n";
    precondition->dump(out);
    out << "Outcomes:\n";
    for (const Outcome& outcome : outcomes) {
        out << std::format(
            "  Probability: {}\n",
            outcome.probability.to_string());
        for (const Effect& effect : outcome.effects) {
            effect.dump(out, "    ");
        }
    }
    out << "Weight:\n";
    if (weight) {
        weight->dump(out);
    } else {
        out << "  None\n";
    }
}

std::vector<DeterminizedAction> Action::determinize() const
{
    std::vector<DeterminizedAction> result;
    result.reserve(outcomes.size());
    for (std::size_t i = 0; i != outcomes.size(); ++i) {
        result.emplace_back(
            std::format("{}_outcome_{}", name, i),
            parameters,
            num_external_parameters,
            precondition,
            outcomes[i].effects,
            weight);
    }
    return result;
}

void Action::uniquify_variables()
{
    type_map.clear();
    for (const TypedObject& parameter : parameters) {
        type_map.insert_or_assign(parameter.name, parameter.type_name);
    }
    precondition = precondition->uniquify_variables(type_map);
    for (Outcome& outcome : outcomes) {
        for (Effect& effect : outcome.effects) {
            effect.uniquify_variables(type_map);
        }
    }
}

DeterminizedAction::DeterminizedAction(
    std::string name,
    std::vector<TypedObject> parameters,
    int num_external_parameters,
    ConditionPtr precondition,
    std::vector<Effect> effects,
    std::optional<Increase> weight)
    : name(std::move(name))
    , parameters(std::move(parameters))
    , num_external_parameters(num_external_parameters)
    , precondition(std::move(precondition))
    , effects(std::move(effects))
    , weight(std::move(weight))
{
    assert(
        0 <= num_external_parameters &&
        num_external_parameters <= static_cast<int>(this->parameters.size()));
    for (const TypedObject& parameter : this->parameters) {
        type_map.insert_or_assign(parameter.name, parameter.type_name);
    }
    this->precondition = this->precondition->uniquify_variables(type_map);
    for (Effect& effect : this->effects) {
        effect.uniquify_variables(type_map);
    }
}

namespace {

std::string format_condition(const std::vector<LiteralPtr>& condition)
{
    return condition | std::views::transform([](const LiteralPtr& literal) {
               return literal->to_string();
           }) |
           std::views::join_with(", "sv) | std::ranges::to<std::string>();
}

bool equal_effects(
    const PropositionalEffect& left,
    const PropositionalEffect& right)
{
    return std::ranges::equal(
               left.first,
               right.first,
               [](const auto& l, const auto& r) { return *l == *r; }) &&
           *left.second == *right.second;
}

} // namespace

PropositionalAction::PropositionalAction(
    std::string name,
    std::vector<LiteralPtr> precondition,
    std::vector<std::pair<common::Rational, std::vector<PropositionalEffect>>>
        outcomes,
    common::Rational weight)
    : name(std::move(name))
    , precondition(std::move(precondition))
    , weight(weight)
{
    for (auto& [probability, effects] : outcomes) {
        StripsOutcome strips_outcome{.probability = probability,
                                     .add_effects = {},
                                     .del_effects = {}};
        for (const PropositionalEffect& effect : effects) {
            if (!effect.second->is_negated()) {
                strips_outcome.add_effects.push_back(effect);
            }
        }
        // Warning: This is O(N^2).
        for (const auto& [condition, literal] : effects) {
            if (!literal->is_negated()) {
                continue;
            }
            PropositionalEffect del_effect{condition,
                                           literal->negate_literal()};
            if (std::ranges::none_of(
                    strips_outcome.add_effects,
                    [&](const PropositionalEffect& add_effect) {
                        return equal_effects(add_effect, del_effect);
                    })) {
                strips_outcome.del_effects.push_back(std::move(del_effect));
            }
        }
        strips_outcomes.push_back(std::move(strips_outcome));
    }
}

void PropositionalAction::dump(std::ostream& out) const
{
    std::println(out, "{}", name);
    for (const LiteralPtr& fact : precondition) {
        std::println(out, "PRE: {}", fact->to_string());
    }
    for (const StripsOutcome& strips_outcome : strips_outcomes) {
        std::println(
            out,
            "PROBABILITY: {}",
            strips_outcome.probability.to_string());
        for (const auto& [condition, fact] : strips_outcome.add_effects) {
            std::println(
                out,
                "  ADD: {} -> {}",
                format_condition(condition),
                fact->to_string());
        }
        for (const auto& [condition, fact] : strips_outcome.del_effects) {
            std::println(
                out,
                "  DEL: {} -> {}",
                format_condition(condition),
                fact->to_string());
        }
    }
    std::println(out, "weight: {}", weight.to_string());
}

} // namespace translate::pddl
