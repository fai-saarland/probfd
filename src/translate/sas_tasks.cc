#include "translate/sas_tasks.h"

#include <algorithm>
#include <compare>
#include <print>

namespace translate {

void SASVariables::output(std::ostream& out) const
{
    std::println(out, "{}", ranges.size());
    for (std::size_t var = 0; var != ranges.size(); ++var) {
        std::println(out, "begin_variable");
        std::println(out, "var{}", var);
        std::println(out, "{}", axiom_layers[var]);
        std::println(out, "{}", ranges[var]);
        for (const std::string& value : value_names[var]) {
            std::println(out, "{}", value);
        }
        std::println(out, "end_variable");
    }
}

int SASVariables::get_encoding_size() const
{
    // A variable with range k has encoding size k + 1 to also give the
    // variable itself some weight.
    int size = static_cast<int>(ranges.size());
    for (const int range : ranges) {
        size += range;
    }
    return size;
}

SASMutexGroup::SASMutexGroup(std::vector<VarValPair> facts)
    : facts(std::move(facts))
{
    std::ranges::sort(this->facts);
}

void SASMutexGroup::output(std::ostream& out) const
{
    std::println(out, "begin_mutex_group");
    std::println(out, "{}", facts.size());
    for (const auto& [var, val] : facts) {
        std::println(out, "{} {}", var, val);
    }
    std::println(out, "end_mutex_group");
}

int SASMutexGroup::get_encoding_size() const
{
    return static_cast<int>(facts.size());
}

void SASInit::output(std::ostream& out) const
{
    std::println(out, "begin_state");
    for (const int val : values) {
        std::println(out, "{}", val);
    }
    std::println(out, "end_state");
}

SASGoal::SASGoal(std::vector<VarValPair> pairs)
    : pairs(std::move(pairs))
{
    std::ranges::sort(this->pairs);
}

void SASGoal::output(std::ostream& out) const
{
    std::println(out, "begin_goal");
    std::println(out, "{}", pairs.size());
    for (const auto& [var, val] : pairs) {
        std::println(out, "{} {}", var, val);
    }
    std::println(out, "end_goal");
}

int SASGoal::get_encoding_size() const
{
    return static_cast<int>(pairs.size());
}

SASOutcome::SASOutcome(Rational probability, std::vector<SASEffect> cond_eff)
    : probability(probability)
    , cond_eff(std::move(cond_eff))
{
    std::ranges::sort(this->cond_eff);
    const auto [first, last] = std::ranges::unique(this->cond_eff);
    this->cond_eff.erase(first, last);
}

void SASOutcome::output(std::ostream& out) const
{
    std::println(out, "{}", probability.to_string());
    std::println(out, "{}", cond_eff.size());
    for (const SASEffect& effect : cond_eff) {
        std::print(out, "{} ", effect.condition.size());
        for (const auto& [cvar, cval] : effect.condition) {
            std::print(out, "{} {} ", cvar, cval);
        }
        std::println(out, "{} {}", effect.fact.first, effect.fact.second);
    }
}

int SASOutcome::get_encoding_size() const
{
    int size = 1;
    for (const SASEffect& effect : cond_eff) {
        size += 1 + static_cast<int>(effect.condition.size());
    }
    return size;
}

bool operator<(const SASOutcome& left, const SASOutcome& right)
{
    if (left.probability != right.probability) {
        return left.probability < right.probability;
    }
    return left.cond_eff < right.cond_eff;
}

SASOperator::SASOperator(
    std::string name,
    std::vector<VarValPair> precondition,
    std::vector<SASOutcome> outcomes,
    Rational cost)
    : name(std::move(name))
    , precondition(std::move(precondition))
    , outcomes(std::move(outcomes))
    , cost(cost)
{
    std::ranges::sort(this->precondition);
}

void SASOperator::output(std::ostream& out) const
{
    std::println(out, "begin_operator");
    // The name without its parentheses.
    std::println(out, "{}", name.substr(1, name.size() - 2));
    std::println(out, "{}", precondition.size());
    for (const auto& [var, val] : precondition) {
        std::println(out, "{} {}", var, val);
    }
    std::println(out, "{}", outcomes.size());
    for (const SASOutcome& outcome : outcomes) {
        outcome.output(out);
    }
    std::println(out, "{}", cost.to_string());
    std::println(out, "end_operator");
}

int SASOperator::get_encoding_size() const
{
    int size = 1;
    for (const SASOutcome& outcome : outcomes) {
        size += outcome.get_encoding_size();
    }
    return size;
}

SASAxiom::SASAxiom(std::vector<VarValPair> condition, VarValPair effect)
    : condition(std::move(condition))
    , effect(effect)
{
    std::ranges::sort(this->condition);
}

void SASAxiom::output(std::ostream& out) const
{
    std::println(out, "begin_rule");
    std::println(out, "{}", condition.size());
    for (const auto& [var, val] : condition) {
        std::println(out, "{} {}", var, val);
    }
    std::println(
        out,
        "{} {} {}",
        effect.first,
        1 - effect.second,
        effect.second);
    std::println(out, "end_rule");
}

int SASAxiom::get_encoding_size() const
{
    return 1 + static_cast<int>(condition.size());
}

SASTask::SASTask(
    SASVariables variables,
    std::vector<SASMutexGroup> mutexes,
    SASInit init,
    SASGoal goal,
    std::optional<Rational> goal_reward,
    std::vector<SASOperator> operators,
    std::vector<SASAxiom> axioms,
    pddl::Metric metric,
    bool rewards)
    : variables(std::move(variables))
    , mutexes(std::move(mutexes))
    , init(std::move(init))
    , goal(std::move(goal))
    , goal_reward(goal_reward)
    , operators(std::move(operators))
    , axioms(std::move(axioms))
    , metric(metric)
    , rewards(rewards)
{
    std::ranges::stable_sort(
        this->operators,
        [](const SASOperator& left, const SASOperator& right) {
            if (const auto order = left.name <=> right.name; order != 0) {
                return order < 0;
            }
            if (left.outcomes.empty() || right.outcomes.empty()) {
                return left.outcomes.size() < right.outcomes.size();
            }
            return left.outcomes.front() < right.outcomes.front();
        });
    std::ranges::stable_sort(
        this->axioms,
        [](const SASAxiom& left, const SASAxiom& right) {
            if (left.condition != right.condition) {
                return left.condition < right.condition;
            }
            return left.effect < right.effect;
        });
}

void SASTask::output(std::ostream& out, std::ostream& mutex_out) const
{
    std::println(out, "begin_version");
    std::println(out, "1");
    std::println(out, "end_version");
    std::println(out, "begin_metric");
    std::println(out, "{}", std::to_underlying(metric));
    std::println(out, "{}", rewards ? 1 : 0);
    if (goal_reward && *goal_reward != Rational(0)) {
        std::println(out, "{}", goal_reward->to_string());
    } else if (rewards) {
        std::println(out, "0");
    }
    std::println(out, "end_metric");
    variables.output(out);
    init.output(out);
    goal.output(out);
    std::println(out, "{}", operators.size());
    for (const SASOperator& op : operators) {
        op.output(out);
    }
    std::println(out, "{}", axioms.size());
    for (const SASAxiom& axiom : axioms) {
        axiom.output(out);
    }
    std::println(out, "{}", mutexes.size());
    for (const SASMutexGroup& mutex : mutexes) {
        mutex.output(mutex_out);
    }
}

int SASTask::get_encoding_size() const
{
    int size = variables.get_encoding_size();
    for (const SASMutexGroup& mutex : mutexes) {
        size += mutex.get_encoding_size();
    }
    size += goal.get_encoding_size();
    for (const SASOperator& op : operators) {
        size += op.get_encoding_size();
    }
    for (const SASAxiom& axiom : axioms) {
        size += axiom.get_encoding_size();
    }
    return size;
}

} // namespace translate
