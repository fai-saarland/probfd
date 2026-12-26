#include "translate/pddl/tasks.h"

#include <algorithm>
#include <array>
#include <format>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

using namespace std::string_view_literals;

namespace translate::pddl {

namespace {

constexpr std::array<std::string_view, 16> KNOWN_REQUIREMENTS{
    ":strips",
    ":adl",
    ":typing",
    ":negation",
    ":equality",
    ":negative-preconditions",
    ":disjunctive-preconditions",
    ":existential-preconditions",
    ":universal-preconditions",
    ":quantified-preconditions",
    ":conditional-effects",
    ":derived-predicates",
    ":action-costs",
    ":probabilistic-effects",
    ":rewards",
    ":mdp"};

} // namespace

Requirements::Requirements(std::vector<std::string> requirements)
    : requirements(std::move(requirements))
{
    for (const std::string& requirement : this->requirements) {
        if (!std::ranges::contains(KNOWN_REQUIREMENTS, requirement)) {
            throw std::invalid_argument(
                std::format("Unknown requirement '{}'.", requirement));
        }
    }
}

std::string Requirements::to_string() const
{
    return requirements | std::views::join_with(", "sv) |
           std::ranges::to<std::string>();
}

std::string to_string(const InitElement& element)
{
    if (const auto* atom = std::get_if<AtomPtr>(&element)) {
        return (*atom)->to_string();
    }
    return std::get<Assign>(element).to_string();
}

const Axiom&
Task::add_axiom(std::vector<TypedObject> parameters, ConditionPtr condition)
{
    std::string name = std::format("new-axiom@{}", axiom_counter);
    ++axiom_counter;
    const int num_parameters = static_cast<int>(parameters.size());
    predicates.emplace_back(name, parameters);
    axioms.emplace_back(
        std::move(name),
        std::move(parameters),
        num_parameters,
        std::move(condition));
    return axioms.back();
}

void Task::dump(std::ostream& out) const
{
    out << std::format(
        "Problem {}: {} [{}]\n",
        domain_name,
        task_name,
        requirements.to_string());
    out << "Types:\n";
    for (const Type& type : types) {
        out << std::format("  {}\n", type.to_string());
    }
    out << "Objects:\n";
    for (const TypedObject& object : objects) {
        out << std::format("  {}\n", object.to_string());
    }
    out << "Predicates:\n";
    for (const Predicate& predicate : predicates) {
        out << std::format("  {}\n", predicate.to_string());
    }
    out << "Functions:\n";
    for (const Function& function : functions) {
        out << std::format("  {}\n", function.to_string());
    }
    out << "Init:\n";
    for (const InitElement& fact : init) {
        out << std::format("  {}\n", to_string(fact));
    }
    out << "Goal:\n";
    goal->dump(out);
    if (goal_reward && *goal_reward != common::Rational(0)) {
        out << "Goal Reward:\n";
        out << std::format("{}\n", goal_reward->to_string());
    }
    out << "Actions:\n";
    for (const Action& action : actions) {
        action.dump(out);
    }
    if (!axioms.empty()) {
        out << "Axioms:\n";
        for (const Axiom& axiom : axioms) {
            axiom.dump(out);
        }
    }
}

} // namespace translate::pddl
