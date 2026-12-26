#include "translate/pddl/effects.h"

#include "translate/common/errors.h"

#include <cassert>
#include <cstddef>
#include <format>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>

using namespace std::string_view_literals;

namespace translate::pddl {

namespace {

template <typename Type, typename Pointer>
const Type* as(const Pointer& pointer)
{
    return dynamic_cast<const Type*>(pointer.get());
}

AnyEffectPtr make_conjunction(std::vector<AnyEffectPtr> effects)
{
    return std::make_shared<const ConjunctiveEffect>(std::move(effects));
}

std::shared_ptr<const CostEffect>
make_cost_effect(const ExpressionPtr& fluent, std::vector<ExpressionPtr> sum)
{
    return std::make_shared<const CostEffect>(Increase(
        fluent,
        std::make_shared<const ArithmeticExpression>("+", std::move(sum))));
}

} // namespace

Effect::Effect(
    std::vector<TypedObject> parameters,
    ConditionPtr condition,
    LiteralPtr literal)
    : parameters(std::move(parameters))
    , condition(std::move(condition))
    , literal(std::move(literal))
{
}

bool operator==(const Effect& left, const Effect& right)
{
    return left.parameters == right.parameters &&
           *left.condition == *right.condition &&
           *left.literal == *right.literal;
}

void Effect::dump(std::ostream& out, std::string_view indent) const
{
    std::string current_indent(indent);
    if (!parameters.empty()) {
        out << std::format(
            "{}forall {}\n",
            current_indent,
            parameters | std::views::transform(&TypedObject::to_string) |
                std::views::join_with(", "sv) | std::ranges::to<std::string>());
        current_indent += "  ";
    }
    if (!as<Truth>(condition)) {
        out << std::format("{}if\n", current_indent);
        condition->dump(out, std::format("{}  ", current_indent));
        out << std::format("{}then\n", current_indent);
        current_indent += "  ";
    }
    out << std::format("{}{}\n", current_indent, literal->to_string());
}

void Effect::uniquify_variables(TypeMap& type_map)
{
    Renamings renamings;
    for (TypedObject& parameter : parameters) {
        parameter = parameter.uniquify_name(type_map, renamings);
    }
    condition = condition->uniquify_variables(type_map, renamings);
    literal = literal->rename_variables(renamings);
}

ConjunctiveEffect::ConjunctiveEffect(std::vector<AnyEffectPtr> effects)
{
    for (AnyEffectPtr& effect : effects) {
        if (const auto* conjunction = as<ConjunctiveEffect>(effect)) {
            this->effects.insert(
                this->effects.end(),
                conjunction->effects.begin(),
                conjunction->effects.end());
        } else {
            this->effects.push_back(std::move(effect));
        }
    }
}

const std::vector<AnyEffectPtr>& ConjunctiveEffect::get_effects() const
{
    return effects;
}

AnyEffectPtr ConjunctiveEffect::normalize() const
{
    std::vector<AnyEffectPtr> new_effects;
    new_effects.reserve(effects.size());
    for (const AnyEffectPtr& effect : effects) {
        new_effects.push_back(effect->normalize());
    }

    std::vector<const ProbabilisticEffect*> probabilistic_effects;
    std::vector<AnyEffectPtr> normal_effects;
    for (const AnyEffectPtr& effect : new_effects) {
        if (const auto* probabilistic = as<ProbabilisticEffect>(effect)) {
            probabilistic_effects.push_back(probabilistic);
        } else {
            normal_effects.push_back(effect);
        }
    }

    if (probabilistic_effects.empty()) {
        return make_conjunction(std::move(new_effects));
    }

    /*
      Use the rule
      (p1->e1|...|pm->em) /\ (p1'->e1'|...|pn'->en') =
      p1*p1'->(e1/\e1')|p1*p2'->(e1/\e2')|...|pm*pn'->(em/\en')
      to reduce all involved probabilistic effects to a single one. The
      index of the first probabilistic effect changes fastest.
    */
    std::vector<std::size_t> indices(probabilistic_effects.size(), 0);
    std::vector<ProbabilisticOutcomeEffect> multiplied_out_pairs;

    for (;;) {
        common::Rational product_probability(1);
        std::vector<AnyEffectPtr> outcome_effects;
        outcome_effects.reserve(probabilistic_effects.size());

        for (std::size_t i = 0; i != probabilistic_effects.size(); ++i) {
            const auto& pairs =
                probabilistic_effects[i]->get_effect_probability_pairs();
            assert(indices[i] < pairs.size());
            const ProbabilisticOutcomeEffect& pair = pairs[indices[i]];
            product_probability *= pair.probability;
            outcome_effects.push_back(pair.effect);
        }

        multiplied_out_pairs.push_back(
            {.probability = product_probability,
             .effect = make_conjunction(std::move(outcome_effects))});

        bool advanced = false;
        for (std::size_t i = 0; i != probabilistic_effects.size(); ++i) {
            const auto& pairs =
                probabilistic_effects[i]->get_effect_probability_pairs();
            if (indices[i] + 1 < pairs.size()) {
                ++indices[i];
                advanced = true;
                break;
            }
            indices[i] = 0;
        }

        if (!advanced) {
            break;
        }
    }

    // Now use the rule e /\ (p1->e1|...|pk->ek) = p1->(e/\e1)|...|pk->(e/\ek).
    std::vector<ProbabilisticOutcomeEffect> new_pairs;
    new_pairs.reserve(multiplied_out_pairs.size());
    for (ProbabilisticOutcomeEffect& pair : multiplied_out_pairs) {
        std::vector<AnyEffectPtr> outcome_effects{std::move(pair.effect)};
        outcome_effects.insert(
            outcome_effects.end(),
            normal_effects.begin(),
            normal_effects.end());
        new_pairs.push_back(
            {.probability = pair.probability,
             .effect = make_conjunction(std::move(outcome_effects))});
    }

    return std::make_shared<const ProbabilisticEffect>(std::move(new_pairs));
}

ExtractedCost ConjunctiveEffect::extract_cost() const
{
    std::vector<AnyEffectPtr> new_effects;
    std::vector<std::shared_ptr<const CostEffect>> cost_effects;
    for (const AnyEffectPtr& effect : effects) {
        if (auto cost_effect =
                std::dynamic_pointer_cast<const CostEffect>(effect)) {
            cost_effects.push_back(std::move(cost_effect));
        } else {
            new_effects.push_back(effect);
        }
    }

    AnyEffectPtr conjunction = make_conjunction(std::move(new_effects));

    if (cost_effects.empty()) {
        return {.cost_effect = nullptr,
                .remaining_effect = std::move(conjunction)};
    }

    if (cost_effects.size() == 1) {
        return {.cost_effect = std::move(cost_effects.front()),
                .remaining_effect = std::move(conjunction)};
    }

    // If multiple cost effects appear, their costs are additive.
    const ExpressionPtr& first_fluent =
        cost_effects.front()->get_effect().get_fluent();
    std::vector<ExpressionPtr> sum_expressions;
    sum_expressions.reserve(cost_effects.size());
    for (const auto& cost_effect : cost_effects) {
        assert(*cost_effect->get_effect().get_fluent() == *first_fluent);
        sum_expressions.push_back(cost_effect->get_effect().get_expression());
    }

    return {.cost_effect =
                make_cost_effect(first_fluent, std::move(sum_expressions)),
            .remaining_effect = std::move(conjunction)};
}

UniversalEffect::UniversalEffect(
    std::vector<TypedObject> parameters,
    AnyEffectPtr effect)
    : parameters(std::move(parameters))
{
    if (const auto* universal = as<UniversalEffect>(effect)) {
        this->parameters.insert(
            this->parameters.end(),
            universal->parameters.begin(),
            universal->parameters.end());
        this->effect = universal->effect;
    } else {
        this->effect = std::move(effect);
    }
}

const std::vector<TypedObject>& UniversalEffect::get_parameters() const
{
    return parameters;
}

const AnyEffectPtr& UniversalEffect::get_effect() const
{
    return effect;
}

AnyEffectPtr UniversalEffect::normalize() const
{
    AnyEffectPtr norm_effect = effect->normalize();

    /*
      Probabilistic effects within universal effects make normalization
      impossible. Pulling the probabilistic effects out of the universal
      quantification would require instantiating the forall and treating it
      as a normal conjunction, but instantiation is done later in the
      translator. Even then, this would most likely lead to an unmanagable
      combinatorical explosion.
    */
    if (as<ProbabilisticEffect>(norm_effect)) {
        throw common::UnsupportedError(
            "Probabilistic effects within universal effects are not "
            "supported.");
    }

    if (const auto* conjunction = as<ConjunctiveEffect>(norm_effect)) {
        std::vector<AnyEffectPtr> new_effects;
        new_effects.reserve(conjunction->get_effects().size());
        for (const AnyEffectPtr& nested : conjunction->get_effects()) {
            if (as<CostEffect>(nested)) {
                throw common::UnsupportedError(
                    "Costs within universal effects are not supported.");
            }
            assert(
                as<SimpleEffect>(nested) || as<ConditionalEffect>(nested) ||
                as<UniversalEffect>(nested));
            new_effects.push_back(
                std::make_shared<const UniversalEffect>(parameters, nested));
        }
        return make_conjunction(std::move(new_effects));
    }

    return std::make_shared<const UniversalEffect>(
        parameters,
        std::move(norm_effect));
}

ExtractedCost UniversalEffect::extract_cost() const
{
    if (effect->extract_cost().cost_effect) {
        throw common::UnsupportedError(
            "Costs within universal effects are not supported.");
    }
    return {.cost_effect = nullptr, .remaining_effect = shared_from_this()};
}

ConditionalEffect::ConditionalEffect(
    ConditionPtr condition,
    AnyEffectPtr effect)
{
    if (const auto* conditional = as<ConditionalEffect>(effect)) {
        this->condition = std::make_shared<const Conjunction>(
            std::vector{std::move(condition), conditional->condition});
        this->effect = conditional->effect;
    } else {
        this->condition = std::move(condition);
        this->effect = std::move(effect);
    }
}

const ConditionPtr& ConditionalEffect::get_condition() const
{
    return condition;
}

const AnyEffectPtr& ConditionalEffect::get_effect() const
{
    return effect;
}

AnyEffectPtr ConditionalEffect::normalize() const
{
    AnyEffectPtr norm_effect = effect->normalize();

    if (const auto* conjunction = as<ConjunctiveEffect>(norm_effect)) {
        std::vector<AnyEffectPtr> new_effects;
        new_effects.reserve(conjunction->get_effects().size());
        for (const AnyEffectPtr& nested : conjunction->get_effects()) {
            if (as<CostEffect>(nested)) {
                throw common::UnsupportedError(
                    "Costs within conditional effects are not supported.");
            }
            if (const auto* universal = as<UniversalEffect>(nested)) {
                /*
                  As for a universal effect directly within the conditional
                  effect, the condition moves into the universal effect.
                */
                new_effects.push_back(
                    std::make_shared<const UniversalEffect>(
                        universal->get_parameters(),
                        std::make_shared<const ConditionalEffect>(
                            condition,
                            universal->get_effect())));
                continue;
            }
            assert(as<SimpleEffect>(nested) || as<ConditionalEffect>(nested));
            new_effects.push_back(
                std::make_shared<const ConditionalEffect>(condition, nested));
        }
        return make_conjunction(std::move(new_effects));
    }

    if (const auto* universal = as<UniversalEffect>(norm_effect)) {
        return std::make_shared<const UniversalEffect>(
            universal->get_parameters(),
            std::make_shared<const ConditionalEffect>(
                condition,
                universal->get_effect()));
    }

    if (const auto* probabilistic = as<ProbabilisticEffect>(norm_effect)) {
        /*
          The condition applies to each outcome.
        */
        std::vector<ProbabilisticOutcomeEffect> new_pairs;
        new_pairs.reserve(probabilistic->get_effect_probability_pairs().size());
        for (const ProbabilisticOutcomeEffect& pair :
             probabilistic->get_effect_probability_pairs()) {
            const auto conditional = std::make_shared<const ConditionalEffect>(
                condition,
                pair.effect);
            new_pairs.push_back(
                {.probability = pair.probability,
                 .effect = conditional->normalize()});
        }
        return std::make_shared<const ProbabilisticEffect>(
            std::move(new_pairs));
    }

    if (as<CostEffect>(norm_effect)) {
        throw common::UnsupportedError(
            "Costs within conditional effects are not supported.");
    }

    return std::make_shared<const ConditionalEffect>(
        condition,
        std::move(norm_effect));
}

ExtractedCost ConditionalEffect::extract_cost() const
{
    return {.cost_effect = nullptr, .remaining_effect = shared_from_this()};
}

ProbabilisticEffect::ProbabilisticEffect(
    std::vector<ProbabilisticOutcomeEffect> effect_probability_pairs)
{
    for (ProbabilisticOutcomeEffect& pair : effect_probability_pairs) {
        if (const auto* probabilistic = as<ProbabilisticEffect>(pair.effect)) {
            for (const ProbabilisticOutcomeEffect& nested :
                 probabilistic->effect_probability_pairs) {
                this->effect_probability_pairs.push_back(
                    {.probability = pair.probability * nested.probability,
                     .effect = nested.effect});
            }
        } else {
            this->effect_probability_pairs.push_back(std::move(pair));
        }
    }
}

const std::vector<ProbabilisticOutcomeEffect>&
ProbabilisticEffect::get_effect_probability_pairs() const
{
    return effect_probability_pairs;
}

AnyEffectPtr ProbabilisticEffect::normalize() const
{
    std::vector<ProbabilisticOutcomeEffect> normalized_pairs;
    normalized_pairs.reserve(effect_probability_pairs.size());
    for (const ProbabilisticOutcomeEffect& pair : effect_probability_pairs) {
        normalized_pairs.push_back(
            {.probability = pair.probability,
             .effect = pair.effect->normalize()});
    }
    return std::make_shared<const ProbabilisticEffect>(
        std::move(normalized_pairs));
}

ExtractedCost ProbabilisticEffect::extract_cost() const
{
    std::vector<ProbabilisticOutcomeEffect> remaining_pairs;
    remaining_pairs.reserve(effect_probability_pairs.size());
    ExpressionPtr fluent;
    std::vector<ExpressionPtr> weighted_cost_exprs;

    for (const ProbabilisticOutcomeEffect& pair : effect_probability_pairs) {
        auto [cost_effect, remaining] = pair.effect->extract_cost();

        if (cost_effect) {
            const Increase& increase = cost_effect->get_effect();
            assert(!fluent || *increase.get_fluent() == *fluent);
            weighted_cost_exprs.push_back(
                std::make_shared<const ArithmeticExpression>(
                    "*",
                    std::vector<ExpressionPtr>{
                        std::make_shared<const NumericConstant>(
                            pair.probability),
                        increase.get_expression()}));
            fluent = increase.get_fluent();
        }

        remaining_pairs.push_back(
            {.probability = pair.probability, .effect = std::move(remaining)});
    }

    std::shared_ptr<const CostEffect> cost_effect;
    if (!weighted_cost_exprs.empty()) {
        cost_effect = make_cost_effect(fluent, std::move(weighted_cost_exprs));
    }

    return {.cost_effect = std::move(cost_effect),
            .remaining_effect = std::make_shared<const ProbabilisticEffect>(
                std::move(remaining_pairs))};
}

SimpleEffect::SimpleEffect(LiteralPtr effect)
    : effect(std::move(effect))
{
}

const LiteralPtr& SimpleEffect::get_effect() const
{
    return effect;
}

AnyEffectPtr SimpleEffect::normalize() const
{
    return shared_from_this();
}

ExtractedCost SimpleEffect::extract_cost() const
{
    return {.cost_effect = nullptr, .remaining_effect = shared_from_this()};
}

CostEffect::CostEffect(Increase effect)
    : effect(std::move(effect))
{
}

const Increase& CostEffect::get_effect() const
{
    return effect;
}

AnyEffectPtr CostEffect::normalize() const
{
    return shared_from_this();
}

ExtractedCost CostEffect::extract_cost() const
{
    return {.cost_effect =
                std::static_pointer_cast<const CostEffect>(shared_from_this()),
            .remaining_effect = make_conjunction({})};
}

} // namespace translate::pddl
