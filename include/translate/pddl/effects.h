#ifndef TRANSLATE_PDDL_EFFECTS_H
#define TRANSLATE_PDDL_EFFECTS_H

#include "translate/pddl/conditions.h"
#include "translate/pddl/f_expression.h"
#include "translate/pddl/pddl_types.h"

#include "translate/rational.h"

#include <memory>
#include <ostream>
#include <string_view>
#include <vector>

namespace translate::pddl {

/*
  A normalized effect: a literal that holds after the action for all values
  of the parameters for which the condition holds. Like Effect in
  effects.py.
*/
struct Effect {
    std::vector<TypedObject> parameters;
    ConditionPtr condition;
    LiteralPtr literal;

    Effect(
        std::vector<TypedObject> parameters,
        ConditionPtr condition,
        LiteralPtr literal);

    friend bool operator==(const Effect& left, const Effect& right);

    void dump(std::ostream& out, std::string_view indent = "  ") const;

    /*
      Renames the parameters whose names already occur in the type map, in
      the condition and the literal too, and adds their names to the type
      map.
    */
    void uniquify_variables(TypeMap& type_map);
};

// One outcome of an action: its probability and its effects.
struct Outcome {
    Rational probability;
    std::vector<Effect> effects;
};

class AnyEffect;
class CostEffect;

using AnyEffectPtr = std::shared_ptr<const AnyEffect>;

// The result of AnyEffect::extract_cost.
struct ExtractedCost {
    // The cost effect, or nullptr if there is none.
    std::shared_ptr<const CostEffect> cost_effect;

    // The effect without the cost effect.
    AnyEffectPtr remaining_effect;
};

/*
  An effect as the parser reads it, before it is split into outcomes and
  effects: AnyEffect in effects.py. Effects of this kind are immutable and
  must be created with std::make_shared.
*/
class AnyEffect : public std::enable_shared_from_this<AnyEffect> {
public:
    virtual ~AnyEffect() = default;

    /*
      Brings the effect into the form
      [ProbabilisticEffect] [ConjunctiveEffect] [UniversalEffect]
      [ConditionalEffect] SimpleEffect, where the cost effects can appear in
      place of the simple effects. Throws SystemExit for nestings that are
      not supported.
    */
    virtual AnyEffectPtr normalize() const = 0;

    /*
      Separates the cost effect from a normalized effect. Throws SystemExit
      for costs within universal effects.
    */
    virtual ExtractedCost extract_cost() const = 0;
};

class ConjunctiveEffect : public AnyEffect {
    std::vector<AnyEffectPtr> effects;

public:
    // Nested conjunctive effects are flattened.
    explicit ConjunctiveEffect(std::vector<AnyEffectPtr> effects);

    const std::vector<AnyEffectPtr>& get_effects() const;

    AnyEffectPtr normalize() const override;

    ExtractedCost extract_cost() const override;
};

class UniversalEffect : public AnyEffect {
    std::vector<TypedObject> parameters;
    AnyEffectPtr effect;

public:
    // A nested universal effect is merged into this one.
    UniversalEffect(std::vector<TypedObject> parameters, AnyEffectPtr effect);

    const std::vector<TypedObject>& get_parameters() const;

    const AnyEffectPtr& get_effect() const;

    AnyEffectPtr normalize() const override;

    ExtractedCost extract_cost() const override;
};

class ConditionalEffect : public AnyEffect {
    ConditionPtr condition;
    AnyEffectPtr effect;

public:
    /*
      A nested conditional effect is merged into this one: the conditions
      form a conjunction.
    */
    ConditionalEffect(ConditionPtr condition, AnyEffectPtr effect);

    const ConditionPtr& get_condition() const;

    const AnyEffectPtr& get_effect() const;

    AnyEffectPtr normalize() const override;

    ExtractedCost extract_cost() const override;
};

// An effect with its probability, as part of a probabilistic effect.
struct ProbabilisticOutcomeEffect {
    Rational probability;
    AnyEffectPtr effect;
};

class ProbabilisticEffect : public AnyEffect {
    std::vector<ProbabilisticOutcomeEffect> effect_probability_pairs;

public:
    /*
      Nested probabilistic effects are flattened: their probabilities are
      multiplied with the probability of their outcome.
    */
    explicit ProbabilisticEffect(
        std::vector<ProbabilisticOutcomeEffect> effect_probability_pairs);

    const std::vector<ProbabilisticOutcomeEffect>&
    get_effect_probability_pairs() const;

    AnyEffectPtr normalize() const override;

    ExtractedCost extract_cost() const override;
};

class SimpleEffect : public AnyEffect {
    LiteralPtr effect;

public:
    explicit SimpleEffect(LiteralPtr effect);

    const LiteralPtr& get_effect() const;

    AnyEffectPtr normalize() const override;

    ExtractedCost extract_cost() const override;
};

class CostEffect : public AnyEffect {
    Increase effect;

public:
    explicit CostEffect(Increase effect);

    const Increase& get_effect() const;

    AnyEffectPtr normalize() const override;

    /*
      The remaining effect is an empty conjunctive effect. (The Python
      translator has none and fails for such effects.)
    */
    ExtractedCost extract_cost() const override;
};

} // namespace translate::pddl

#endif
