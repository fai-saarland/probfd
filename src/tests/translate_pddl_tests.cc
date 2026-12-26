#include <gtest/gtest.h>

#include "translate/pddl/actions.h"
#include "translate/pddl/axioms.h"
#include "translate/pddl/conditions.h"
#include "translate/pddl/effects.h"
#include "translate/pddl/f_expression.h"
#include "translate/pddl/functions.h"
#include "translate/pddl/pddl_types.h"
#include "translate/pddl/predicates.h"
#include "translate/pddl/tasks.h"

#include "translate/common/errors.h"
#include "translate/common/rational.h"

#include <format>
#include <memory>
#include <optional>
#include <ostream>
#include <ranges>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace std::string_view_literals;

/*
  The expected texts are the reference output of the translator for the
  same objects.
*/

using namespace translate::pddl;

using translate::common::Rational;
using translate::common::UnsupportedError;

namespace {

std::shared_ptr<const Atom>
atom(std::string predicate, std::vector<std::string> args = {})
{
    return std::make_shared<const Atom>(std::move(predicate), std::move(args));
}

std::shared_ptr<const NegatedAtom>
negated(std::string predicate, std::vector<std::string> args = {})
{
    return std::make_shared<const NegatedAtom>(
        std::move(predicate),
        std::move(args));
}

ConditionPtr conjunction(std::vector<ConditionPtr> parts)
{
    return std::make_shared<const Conjunction>(std::move(parts));
}

ConditionPtr disjunction(std::vector<ConditionPtr> parts)
{
    return std::make_shared<const Disjunction>(std::move(parts));
}

ConditionPtr truth()
{
    return std::make_shared<const Truth>();
}

ConditionPtr falsity()
{
    return std::make_shared<const Falsity>();
}

ConditionPtr forall(std::vector<TypedObject> parameters, ConditionPtr part)
{
    return std::make_shared<const UniversalCondition>(
        std::move(parameters),
        std::vector{std::move(part)});
}

ConditionPtr exists(std::vector<TypedObject> parameters, ConditionPtr part)
{
    return std::make_shared<const ExistentialCondition>(
        std::move(parameters),
        std::vector{std::move(part)});
}

TypedObject object(std::string name, std::string type_name = "object")
{
    return TypedObject(std::move(name), std::move(type_name));
}

ExpressionPtr constant(Rational value)
{
    return std::make_shared<const NumericConstant>(value);
}

ExpressionPtr pne(std::string symbol, std::vector<std::string> args = {})
{
    return std::make_shared<const PrimitiveNumericExpression>(
        std::move(symbol),
        std::move(args));
}

ExpressionPtr arithmetic(std::string operation, std::vector<ExpressionPtr> args)
{
    return std::make_shared<const ArithmeticExpression>(
        std::move(operation),
        std::move(args));
}

AnyEffectPtr simple(LiteralPtr literal)
{
    return std::make_shared<const SimpleEffect>(std::move(literal));
}

AnyEffectPtr cost(Rational value)
{
    return std::make_shared<const CostEffect>(
        Increase(pne("total-cost"), constant(value)));
}

AnyEffectPtr all_of(std::vector<AnyEffectPtr> effects)
{
    return std::make_shared<const ConjunctiveEffect>(std::move(effects));
}

AnyEffectPtr when(ConditionPtr condition, AnyEffectPtr effect)
{
    return std::make_shared<const ConditionalEffect>(
        std::move(condition),
        std::move(effect));
}

AnyEffectPtr for_each(std::vector<TypedObject> parameters, AnyEffectPtr effect)
{
    return std::make_shared<const UniversalEffect>(
        std::move(parameters),
        std::move(effect));
}

AnyEffectPtr
probabilistic(std::vector<ProbabilisticOutcomeEffect> effect_probability_pairs)
{
    return std::make_shared<const ProbabilisticEffect>(
        std::move(effect_probability_pairs));
}

std::string dump(const ConditionPtr& condition)
{
    std::ostringstream out;
    condition->dump(out);
    return out.str();
}

/*
  Prints an effect tree with the classes and fields of its effects. The
  translator itself does not need such a dump.
*/
void dump_effect(
    std::ostream& out,
    const AnyEffect& effect,
    const std::string& indent = "  ")
{
    const std::string nested_indent = std::format("{}  ", indent);
    if (const auto* conjunctive =
            dynamic_cast<const ConjunctiveEffect*>(&effect)) {
        out << std::format("{}and\n", indent);
        for (const AnyEffectPtr& nested : conjunctive->get_effects()) {
            dump_effect(out, *nested, nested_indent);
        }
    } else if (const auto* universal =
                   dynamic_cast<const UniversalEffect*>(&effect)) {
        out << std::format(
            "{}forall {}\n",
            indent,
            universal->get_parameters() |
                std::views::transform(&TypedObject::to_string) |
                std::views::join_with(", "sv) | std::ranges::to<std::string>());
        dump_effect(out, *universal->get_effect(), nested_indent);
    } else if (const auto* conditional =
                   dynamic_cast<const ConditionalEffect*>(&effect)) {
        out << std::format("{}if\n", indent);
        conditional->get_condition()->dump(out, nested_indent);
        out << std::format("{}then\n", indent);
        dump_effect(out, *conditional->get_effect(), nested_indent);
    } else if (const auto* probabilistic_effect =
                   dynamic_cast<const ProbabilisticEffect*>(&effect)) {
        out << std::format("{}probabilistic\n", indent);
        const std::string pair_indent = std::format("{}    ", indent);
        for (const ProbabilisticOutcomeEffect& pair :
             probabilistic_effect->get_effect_probability_pairs()) {
            out << std::format(
                "{}{}\n",
                nested_indent,
                pair.probability.to_string());
            dump_effect(out, *pair.effect, pair_indent);
        }
    } else if (const auto* simple_effect =
                   dynamic_cast<const SimpleEffect*>(&effect)) {
        out << std::format(
            "{}{}\n",
            indent,
            simple_effect->get_effect()->to_string());
    } else {
        const auto& cost_effect = dynamic_cast<const CostEffect&>(effect);
        out << std::format(
            "{}{}\n",
            indent,
            cost_effect.get_effect().to_string());
    }
}

// Normalizes the effect and extracts the cost, as the parser does.
std::string normalize(const AnyEffectPtr& effect)
{
    std::ostringstream out;
    const AnyEffectPtr normalized = effect->normalize();
    dump_effect(out, *normalized);
    const auto [cost_effect, remaining] = normalized->extract_cost();
    out << std::format(
        "cost: {}\n",
        cost_effect ? cost_effect->get_effect().to_string() : "None");
    dump_effect(out, *remaining);
    return out.str();
}

Task create_task()
{
    std::vector<Type> types{Type("object"),
                            Type("block", "object"),
                            Type("table", "object")};
    std::vector<TypedObject> objects{object("a", "block"),
                                     object("b", "block"),
                                     object("t", "table")};
    std::vector<Predicate> predicates{
        Predicate("on", {object("?x", "block"), object("?y")}),
        Predicate("clear", {object("?x")}),
        Predicate("=", {object("?x"), object("?y")})};
    std::vector<Function> functions{
        Function("total-cost", {}, "number"),
        Function("weight", {object("?b", "block")}, "number")};
    std::vector<InitElement> init{
        Assign(pne("weight", {"a"}), constant(Rational(3, 2))),
        atom("on", {"a", "t"}),
        atom("clear", {"a"})};
    ConditionPtr goal = conjunction(
        {atom("on", {"a", "b"}),
         negated("clear", {"b"}),
         exists({object("?z", "table")}, atom("on", {"b", "?z"}))});

    ConditionPtr precondition = conjunction(
        {atom("clear", {"?x"}),
         exists(
             {object("?x", "block")},
             conjunction(
                 {atom("on", {"?x", "?y"}), negated("=", {"?x", "?y"})})),
         forall(
             {object("?y", "table")},
             disjunction({atom("clear", {"?y"}), falsity()}))});
    std::vector<Effect> effects_1{Effect({}, truth(), atom("on", {"?x", "?y"})),
                                  Effect(
                                      {object("?x", "block")},
                                      conjunction({atom("on", {"?x", "?y"})}),
                                      negated("clear", {"?x"}))};
    std::vector<Effect> effects_2{
        Effect({object("?w")}, truth(), negated("on", {"?w", "?y"}))};
    Increase weight(
        pne("total-cost"),
        arithmetic(
            "+",
            {arithmetic("*", {constant(Rational(1, 3)), constant(2)}),
             std::make_shared<const UnaryArithmeticExpression>(
                 "-",
                 pne("weight", {"?x"}))}));

    std::vector<Action> actions;
    actions.emplace_back(
        "move",
        std::vector{object("?x", "block"), object("?y")},
        2,
        precondition,
        std::vector{
            Outcome{.probability = Rational(1, 3), .effects = effects_1},
            Outcome{.probability = Rational(2, 3), .effects = effects_2}},
        weight);
    actions.emplace_back(
        "noop",
        std::vector<TypedObject>{},
        0,
        conjunction({}),
        std::vector{Outcome{.probability = Rational(1), .effects = {}}},
        std::nullopt);

    std::vector<Axiom> axioms;
    axioms.emplace_back(
        "above",
        std::vector{object("?x"), object("?y"), object("?z")},
        2,
        exists({object("?z")}, atom("on", {"?x", "?z"})));

    return Task{.domain_name = "blocks",
                .task_name = "p01",
                .requirements = Requirements(
                    {":strips", ":typing", ":probabilistic-effects"}),
                .types = std::move(types),
                .objects = std::move(objects),
                .predicates = std::move(predicates),
                .functions = std::move(functions),
                .init = std::move(init),
                .goal = std::move(goal),
                .goal_reward = Rational(5, 2),
                .actions = std::move(actions),
                .axioms = std::move(axioms),
                .metric = Metric::MINIMIZE,
                .metric_fluent = "total-cost"};
}

ConditionPtr create_condition_to_simplify()
{
    return conjunction(
        {truth(),
         conjunction({atom("p"), disjunction({falsity(), atom("q", {"a"})})}),
         disjunction({disjunction({atom("r"), atom("s")}), falsity()}),
         forall({object("?x")}, conjunction({truth()})),
         exists({object("?x")}, conjunction({atom("p", {"?x"}), truth()}))});
}

ConditionPtr uniquify(TypeMap& type_map)
{
    return conjunction(
               {exists(
                    {object("?x", "a"), object("?y", "b")},
                    atom("p", {"?x", "?y"})),
                forall(
                    {object("?y", "c")},
                    exists({object("?y", "d")}, atom("q", {"?x", "?y"}))),
                atom("r", {"?x", "?y"})})
        ->uniquify_variables(type_map);
}

} // namespace

TEST(TranslatePddlTests, test_task_dump)
{
    Task task = create_task();
    const Axiom& axiom = task.add_axiom(
        {object("?v")},
        disjunction({atom("clear", {"?v"}), atom("on", {"?v", "t"})}));
    EXPECT_EQ(axiom.name, "new-axiom@0");

    std::ostringstream out;
    task.dump(out);
    EXPECT_EQ(
        out.str(),
        R"(Problem blocks: p01 [:strips, :typing, :probabilistic-effects]
Types:
  object
  block
  table
Objects:
  a: block
  b: block
  t: table
Predicates:
  on(?x: block, ?y: object)
  clear(?x: object)
  =(?x: object, ?y: object)
  new-axiom@0(?v: object)
Functions:
  total-cost(): number
  weight(?b: block): number
Init:
  PNE weight(a) := NumericConstant 3/2
  Atom on(a, t)
  Atom clear(a)
Goal:
  Conjunction
    Atom on(a, b)
    NegatedAtom clear(b)
    ExistentialCondition ?z: table
      Atom on(b, ?z)
Goal Reward:
5/2
Actions:
move(?x: block, ?y: object)
Precondition:
  Conjunction
    Atom clear(?x)
    ExistentialCondition ?x1: block
      Conjunction
        Atom on(?x1, ?y)
        NegatedAtom =(?x1, ?y)
    UniversalCondition ?y1: table
      Disjunction
        Atom clear(?y1)
        Falsity
Outcomes:
  Probability: 1/3
    Atom on(?x, ?y)
    forall ?x2: block
      if
        Conjunction
          Atom on(?x2, ?y)
      then
        NegatedAtom clear(?x2)
  Probability: 2/3
    forall ?w: object
      NegatedAtom on(?w, ?y)
Weight:
  Increase
    PNE total-cost()
    Arith +(Arith *(NumericConstant 1/3, NumericConstant 2), UnaryArith -(PNE weight(?x)))
noop()
Precondition:
  Conjunction
Outcomes:
  Probability: 1
Weight:
  None
Axioms:
Axiom above(?x: object, ?y: object)
  ExistentialCondition ?z1: object
    Atom on(?x, ?z1)
Axiom new-axiom@0(?v: object)
  Disjunction
    Atom clear(?v)
    Atom on(?v, t)
)");
}

TEST(TranslatePddlTests, test_simplified)
{
    EXPECT_EQ(
        dump(create_condition_to_simplify()->simplified()),
        R"(  Conjunction
    Atom p()
    Atom q(a)
    Disjunction
      Atom r()
      Atom s()
    ExistentialCondition ?x: object
      Atom p(?x)
)");
    EXPECT_EQ(
        dump(conjunction({atom("p"), falsity()})->simplified()),
        "  Falsity\n");
    EXPECT_EQ(
        dump(disjunction({atom("p"), truth()})->simplified()),
        "  Truth\n");
    EXPECT_EQ(dump(disjunction({})->simplified()), "  Falsity\n");
}

TEST(TranslatePddlTests, test_negate)
{
    EXPECT_EQ(dump(create_condition_to_simplify()->negate()), R"(  Disjunction
    Falsity
    Disjunction
      NegatedAtom p()
      Conjunction
        Truth
        NegatedAtom q(a)
    Conjunction
      Conjunction
        NegatedAtom r()
        NegatedAtom s()
      Truth
    ExistentialCondition ?x: object
      Disjunction
        Falsity
    UniversalCondition ?x: object
      Disjunction
        NegatedAtom p(?x)
        Falsity
)");
}

TEST(TranslatePddlTests, test_uniquify_variables)
{
    TypeMap type_map{{"?x", "block"}};
    const ConditionPtr uniquified = uniquify(type_map);
    EXPECT_EQ(dump(uniquified), R"(  Conjunction
    ExistentialCondition ?x1: a, ?y: b
      Atom p(?x1, ?y)
    UniversalCondition ?y1: c
      ExistentialCondition ?y2: d
        Atom q(?x, ?y2)
    Atom r(?x, ?y)
)");
    EXPECT_EQ(
        type_map,
        (TypeMap{{"?x", "block"},
                 {"?x1", "a"},
                 {"?y", "b"},
                 {"?y1", "c"},
                 {"?y2", "d"}}));
    EXPECT_EQ(
        uniquified->free_variables(),
        (std::set<std::string>{"?x", "?y"}));
}

TEST(TranslatePddlTests, test_partial_instantiate)
{
    TypeMap type_map{{"?x", "block"}};
    const ConditionPtr instantiated = uniquify(type_map)->partial_instantiate(
        {{"?x", "obj"}, {"?y1", "other"}});
    EXPECT_EQ(dump(instantiated), R"(  Conjunction
    ExistentialCondition ?x1: a, ?y: b
      Atom p(?x1, ?y)
    UniversalCondition ?y1: c
      ExistentialCondition ?y2: d
        Atom q(obj, ?y2)
    Atom r(obj, ?y)
)");
}

TEST(TranslatePddlTests, test_condition_equality)
{
    EXPECT_EQ(*atom("p", {"a"}), *atom("p", {"a"}));
    EXPECT_NE(*atom("p", {"a"}), *negated("p", {"a"}));
    EXPECT_NE(*atom("p", {"a"}), *atom("p", {"b"}));
    EXPECT_EQ(*truth(), *truth());
    EXPECT_NE(*truth(), *falsity());
    EXPECT_EQ(
        *conjunction({atom("p"), negated("q")}),
        *conjunction({atom("p"), negated("q")}));
    EXPECT_NE(
        *conjunction({atom("p"), negated("q")}),
        *disjunction({atom("p"), negated("q")}));
    EXPECT_NE(
        *exists({object("?x")}, atom("p", {"?x"})),
        *exists({object("?x", "t")}, atom("p", {"?x"})));

    // Conditions of different kinds.
    EXPECT_NE(*atom("a"), *conjunction({atom("b"), atom("c")}));
    EXPECT_NE(
        Effect({}, atom("a"), atom("p")),
        Effect({}, conjunction({atom("b"), atom("c")}), negated("p")));
}

TEST(TranslatePddlTests, test_literal_order)
{
    EXPECT_LT(*atom("a", {"z"}), *atom("b", {"a"}));
    EXPECT_LT(*atom("p", {"a"}), *negated("p", {"b"}));
    EXPECT_LT(*atom("p", {"a"}), *atom("p", {"a", "b"}));
    EXPECT_FALSE(*atom("p", {"a"}) < *negated("p", {"a"}));
    EXPECT_FALSE(*negated("p", {"a"}) < *atom("p", {"a"}));
}

TEST(TranslatePddlTests, test_normalize_multiplies_out)
{
    const AnyEffectPtr effect = all_of(
        {simple(atom("p")),
         probabilistic(
             {{.probability = Rational(1, 2), .effect = simple(atom("q"))},
              {.probability = Rational(1, 2),
               .effect = all_of({simple(atom("r")), cost(2)})}}),
         probabilistic(
             {{.probability = Rational(1, 4), .effect = simple(atom("s"))},
              {.probability = Rational(3, 4), .effect = all_of({})}}),
         for_each(
             {object("?x")},
             when(atom("c", {"?x"}), simple(negated("d", {"?x"})))),
         cost(1)});

    EXPECT_EQ(normalize(effect), R"(  probabilistic
    1/8
      and
        Atom q()
        Atom s()
        Atom p()
        forall ?x: object
          if
            Atom c(?x)
          then
            NegatedAtom d(?x)
        Increase PNE total-cost() NumericConstant 1
    1/8
      and
        Atom r()
        Increase PNE total-cost() NumericConstant 2
        Atom s()
        Atom p()
        forall ?x: object
          if
            Atom c(?x)
          then
            NegatedAtom d(?x)
        Increase PNE total-cost() NumericConstant 1
    3/8
      and
        Atom q()
        Atom p()
        forall ?x: object
          if
            Atom c(?x)
          then
            NegatedAtom d(?x)
        Increase PNE total-cost() NumericConstant 1
    3/8
      and
        Atom r()
        Increase PNE total-cost() NumericConstant 2
        Atom p()
        forall ?x: object
          if
            Atom c(?x)
          then
            NegatedAtom d(?x)
        Increase PNE total-cost() NumericConstant 1
cost: Increase PNE total-cost() Arith +(Arith *(NumericConstant 1/8, NumericConstant 1), Arith *(NumericConstant 1/8, Arith +(NumericConstant 2, NumericConstant 1)), Arith *(NumericConstant 3/8, NumericConstant 1), Arith *(NumericConstant 3/8, Arith +(NumericConstant 2, NumericConstant 1)))
  probabilistic
    1/8
      and
        Atom q()
        Atom s()
        Atom p()
        forall ?x: object
          if
            Atom c(?x)
          then
            NegatedAtom d(?x)
    1/8
      and
        Atom r()
        Atom s()
        Atom p()
        forall ?x: object
          if
            Atom c(?x)
          then
            NegatedAtom d(?x)
    3/8
      and
        Atom q()
        Atom p()
        forall ?x: object
          if
            Atom c(?x)
          then
            NegatedAtom d(?x)
    3/8
      and
        Atom r()
        Atom p()
        forall ?x: object
          if
            Atom c(?x)
          then
            NegatedAtom d(?x)
)");
}

TEST(TranslatePddlTests, test_normalize_merges_nested_effects)
{
    EXPECT_EQ(
        normalize(when(
            atom("c1"),
            when(
                atom("c2"),
                all_of({simple(atom("a")), simple(negated("b"))})))),
        R"(  and
    if
      Conjunction
        Atom c1()
        Atom c2()
    then
      Atom a()
    if
      Conjunction
        Atom c1()
        Atom c2()
    then
      NegatedAtom b()
cost: None
  and
    if
      Conjunction
        Atom c1()
        Atom c2()
    then
      Atom a()
    if
      Conjunction
        Atom c1()
        Atom c2()
    then
      NegatedAtom b()
)");

    EXPECT_EQ(
        normalize(for_each(
            {object("?x", "t")},
            for_each(
                {object("?y", "u")},
                all_of(
                    {simple(atom("p", {"?x"})),
                     when(atom("q", {"?y"}), simple(atom("r")))})))),
        R"(  and
    forall ?x: t, ?y: u
      Atom p(?x)
    forall ?x: t, ?y: u
      if
        Atom q(?y)
      then
        Atom r()
cost: None
  and
    forall ?x: t, ?y: u
      Atom p(?x)
    forall ?x: t, ?y: u
      if
        Atom q(?y)
      then
        Atom r()
)");

    EXPECT_EQ(
        normalize(when(
            atom("c"),
            for_each({object("?x", "t")}, simple(atom("p", {"?x"}))))),
        R"(  forall ?x: t
    if
      Atom c()
    then
      Atom p(?x)
cost: None
  forall ?x: t
    if
      Atom c()
    then
      Atom p(?x)
)");
}

TEST(TranslatePddlTests, test_normalize_flattens_probabilistic_effects)
{
    EXPECT_EQ(
        normalize(probabilistic(
            {{Rational(1, 2),
              probabilistic(
                  {{Rational(1, 3), simple(atom("a"))},
                   {Rational(2, 3), all_of({simple(atom("b")), cost(3)})}})},
             {Rational(1, 2), all_of({simple(atom("c"))})}})),
        R"(  probabilistic
    1/6
      Atom a()
    1/3
      and
        Atom b()
        Increase PNE total-cost() NumericConstant 3
    1/2
      and
        Atom c()
cost: Increase PNE total-cost() Arith +(Arith *(NumericConstant 1/3, NumericConstant 3))
  probabilistic
    1/6
      Atom a()
    1/3
      and
        Atom b()
    1/2
      and
        Atom c()
)");
}

/*
  The following effects test extensions of the input language, so their
  expected texts are not reference output.
*/

TEST(TranslatePddlTests, test_normalize_conditional_probabilistic_effect)
{
    EXPECT_EQ(
        normalize(when(
            atom("c"),
            probabilistic(
                {{Rational(1, 4),
                  all_of({simple(atom("a")), simple(negated("b"))})},
                 {Rational(3, 4), all_of({})}}))),
        R"(  probabilistic
    1/4
      and
        if
          Atom c()
        then
          Atom a()
        if
          Atom c()
        then
          NegatedAtom b()
    3/4
      and
cost: None
  probabilistic
    1/4
      and
        if
          Atom c()
        then
          Atom a()
        if
          Atom c()
        then
          NegatedAtom b()
    3/4
      and
)");
}

TEST(TranslatePddlTests, test_normalize_cost_only_effects)
{
    EXPECT_EQ(
        normalize(cost(2)),
        R"(  Increase PNE total-cost() NumericConstant 2
cost: Increase PNE total-cost() NumericConstant 2
  and
)");

    EXPECT_EQ(
        normalize(probabilistic(
            {{Rational(1, 2), cost(2)}, {Rational(1, 2), simple(atom("p"))}})),
        R"(  probabilistic
    1/2
      Increase PNE total-cost() NumericConstant 2
    1/2
      Atom p()
cost: Increase PNE total-cost() Arith +(Arith *(NumericConstant 1/2, NumericConstant 2))
  probabilistic
    1/2
      and
    1/2
      Atom p()
)");
}

TEST(TranslatePddlTests, test_normalize_conditional_conjunction_of_universals)
{
    EXPECT_EQ(
        normalize(when(
            atom("c"),
            all_of(
                {simple(atom("a")),
                 for_each(
                     {object("?x", "t")},
                     when(atom("d", {"?x"}), simple(negated("p", {"?x"}))))}))),
        R"(  and
    if
      Atom c()
    then
      Atom a()
    forall ?x: t
      if
        Conjunction
          Atom c()
          Atom d(?x)
      then
        NegatedAtom p(?x)
cost: None
  and
    if
      Atom c()
    then
      Atom a()
    forall ?x: t
      if
        Conjunction
          Atom c()
          Atom d(?x)
      then
        NegatedAtom p(?x)
)");
}

TEST(TranslatePddlTests, test_unsupported_effects)
{
    EXPECT_THROW(
        for_each(
            {object("?x")},
            probabilistic(
                {{Rational(1, 2), simple(atom("p", {"?x"}))},
                 {Rational(1, 2), all_of({})}}))
            ->normalize(),
        UnsupportedError);
    EXPECT_THROW(
        for_each({object("?x")}, all_of({simple(atom("p")), cost(1)}))
            ->normalize(),
        UnsupportedError);
    EXPECT_THROW(
        for_each({object("?x")}, cost(1))->normalize()->extract_cost(),
        UnsupportedError);
    EXPECT_THROW(when(atom("c"), cost(1))->normalize(), UnsupportedError);
    EXPECT_THROW(
        when(
            atom("c"),
            probabilistic(
                {{Rational(1, 2), all_of({simple(atom("a")), cost(1)})},
                 {Rational(1, 2), all_of({})}}))
            ->normalize(),
        UnsupportedError);
}

TEST(TranslatePddlTests, test_invalid_model_elements)
{
    EXPECT_THROW(Function("f", {}, "object"), UnsupportedError);
    EXPECT_THROW(Requirements({":strips", ":fluents"}), std::invalid_argument);
}
