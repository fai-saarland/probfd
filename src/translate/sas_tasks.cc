#include "translate/sas_tasks.h"

#include <algorithm>
#include <compare>
#include <string_view>
#include <utility>

namespace translate {

void SASVariables::output(OutputWriter& out) const
{
    out.println("{}", ranges.size());
    for (std::size_t var = 0; var != ranges.size(); ++var) {
        out.println("begin_variable");
        out.println("var{}", var);
        out.println("{}", axiom_layers[var]);
        out.println("{}", ranges[var]);
        for (const std::string& value : value_names[var]) {
            out.println("{}", value);
        }
        out.println("end_variable");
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

SASMutexGroup::SASMutexGroup(std::vector<FactPair> facts)
    : facts(std::move(facts))
{
    std::ranges::sort(this->facts);
}

void SASMutexGroup::output(OutputWriter& out) const
{
    out.println("begin_mutex_group");
    out.println("{}", facts.size());
    for (const auto& [var, val] : facts) {
        out.println("{} {}", var, val);
    }
    out.println("end_mutex_group");
}

int SASMutexGroup::get_encoding_size() const
{
    return static_cast<int>(facts.size());
}

void SASInit::output(OutputWriter& out) const
{
    out.println("begin_state");
    for (const int val : values) {
        out.println("{}", val);
    }
    out.println("end_state");
}

SASGoal::SASGoal(std::vector<FactPair> pairs)
    : pairs(std::move(pairs))
{
    std::ranges::sort(this->pairs);
}

void SASGoal::output(OutputWriter& out) const
{
    out.println("begin_goal");
    out.println("{}", pairs.size());
    for (const auto& [var, val] : pairs) {
        out.println("{} {}", var, val);
    }
    out.println("end_goal");
}

int SASGoal::get_encoding_size() const
{
    return static_cast<int>(pairs.size());
}

SASOutcome::SASOutcome(
    common::Rational probability,
    std::vector<SASEffect> cond_eff)
    : probability(probability)
    , cond_eff(std::move(cond_eff))
{
    std::ranges::sort(this->cond_eff);
    const auto [first, last] = std::ranges::unique(this->cond_eff);
    this->cond_eff.erase(first, last);
}

void SASOutcome::output(OutputWriter& out) const
{
    out.println("{}", probability.to_string());
    out.println("{}", cond_eff.size());
    for (const SASEffect& effect : cond_eff) {
        out.print("{} ", effect.condition.size());
        for (const auto& [cvar, cval] : effect.condition) {
            out.print("{} {} ", cvar, cval);
        }
        out.println("{} {}", effect.fact.var, effect.fact.value);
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
    std::vector<FactPair> precondition,
    std::vector<SASOutcome> outcomes,
    common::Rational cost)
    : name(std::move(name))
    , precondition(std::move(precondition))
    , outcomes(std::move(outcomes))
    , cost(cost)
{
    std::ranges::sort(this->precondition);
}

void SASOperator::output(OutputWriter& out) const
{
    out.println("begin_operator");
    // The name without its parentheses.
    out.println("{}", std::string_view(name).substr(1, name.size() - 2));
    out.println("{}", precondition.size());
    for (const auto& [var, val] : precondition) {
        out.println("{} {}", var, val);
    }
    out.println("{}", outcomes.size());
    for (const SASOutcome& outcome : outcomes) {
        outcome.output(out);
    }
    out.println("{}", cost.to_string());
    out.println("end_operator");
}

int SASOperator::get_encoding_size() const
{
    int size = 1;
    for (const SASOutcome& outcome : outcomes) {
        size += outcome.get_encoding_size();
    }
    return size;
}

SASAxiom::SASAxiom(std::vector<FactPair> condition, FactPair effect)
    : condition(std::move(condition))
    , effect(effect)
{
    std::ranges::sort(this->condition);
}

void SASAxiom::output(OutputWriter& out) const
{
    out.println("begin_rule");
    out.println("{}", condition.size());
    for (const auto& [var, val] : condition) {
        out.println("{} {}", var, val);
    }
    out.println("{} {} {}", effect.var, 1 - effect.value, effect.value);
    out.println("end_rule");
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
    std::optional<common::Rational> goal_reward,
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

void SASTask::output(std::ostream& sas_stream, std::ostream& mutex_stream) const
{
    OutputWriter out(sas_stream);
    OutputWriter mutex_out(mutex_stream);
    out.println("begin_version");
    out.println("1");
    out.println("end_version");
    out.println("begin_metric");
    out.println("{}", std::to_underlying(metric));
    out.println("{}", rewards ? 1 : 0);
    if (goal_reward && *goal_reward != common::Rational(0)) {
        out.println("{}", goal_reward->to_string());
    } else if (rewards) {
        out.println("0");
    }
    out.println("end_metric");
    variables.output(out);
    init.output(out);
    goal.output(out);
    out.println("{}", operators.size());
    for (const SASOperator& op : operators) {
        op.output(out);
    }
    out.println("{}", axioms.size());
    for (const SASAxiom& axiom : axioms) {
        axiom.output(out);
    }
    out.println("{}", mutexes.size());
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
