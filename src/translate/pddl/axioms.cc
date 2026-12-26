#include "translate/pddl/axioms.h"

#include <algorithm>
#include <cassert>
#include <format>
#include <print>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>

using namespace std::string_view_literals;

namespace translate::pddl {

Axiom::Axiom(
    std::string name,
    std::vector<TypedObject> parameters,
    int num_external_parameters,
    ConditionPtr condition)
    : name(std::move(name))
    , parameters(std::move(parameters))
    , num_external_parameters(num_external_parameters)
    , condition(std::move(condition))
{
    assert(
        0 <= num_external_parameters &&
        num_external_parameters <= static_cast<int>(this->parameters.size()));
    uniquify_variables();
}

void Axiom::dump(std::ostream& out) const
{
    const std::span external_parameters(
        parameters.data(),
        static_cast<std::size_t>(num_external_parameters));
    out << std::format(
        "Axiom {}({})\n",
        name,
        external_parameters | std::views::transform(&TypedObject::to_string) |
            std::views::join_with(", "sv) | std::ranges::to<std::string>());
    condition->dump(out);
}

void Axiom::uniquify_variables()
{
    type_map.clear();
    for (const TypedObject& parameter : parameters) {
        type_map.insert_or_assign(parameter.name, parameter.type_name);
    }
    condition = condition->uniquify_variables(type_map);
}

void PropositionalAxiom::dump(std::ostream& out) const
{
    if (effect->is_negated()) {
        std::print(out, "not ");
    }
    std::println(out, "{}", name);
    for (const LiteralPtr& fact : condition) {
        std::println(out, "PRE: {}", fact->to_string());
    }
    std::println(out, "EFF: {}", effect->to_string());
}

bool operator<(const PropositionalAxiom& left, const PropositionalAxiom& right)
{
    if (left.name != right.name) {
        return left.name < right.name;
    }
    const auto [left_part, right_part] = std::ranges::mismatch(
        left.condition,
        right.condition,
        [](const auto& l, const auto& r) { return *l == *r; });
    if (left_part != left.condition.end() &&
        right_part != right.condition.end()) {
        return **left_part < **right_part;
    }
    if (left.condition.size() != right.condition.size()) {
        return left.condition.size() < right.condition.size();
    }
    return *left.effect < *right.effect;
}

} // namespace translate::pddl
