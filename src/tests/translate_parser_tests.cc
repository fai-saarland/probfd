#include <gtest/gtest.h>

#include "translate/pddl_parser/lisp_parser.h"
#include "translate/pddl_parser/parse_error.h"
#include "translate/pddl_parser/parsing_functions.h"

#include "translate/pddl/tasks.h"

#include "translate/system_exit.h"

#include <cassert>
#include <format>
#include <sstream>
#include <string>
#include <string_view>

/*
  The expected texts are the output of the Python parser for the same files,
  except where the tests say otherwise.
*/

using namespace translate::pddl_parser;

namespace {

constexpr std::string_view DOMAIN = R"((define (domain d)
 (:requirements :strips :typing)
 (:types block)
 (:predicates (on ?x - block ?y) (clear ?x))
 (:action a :parameters (?x - block)
  :precondition (clear ?x)
  :effect (and (not (clear ?x)) (increase (total-cost) 1)))))";

constexpr std::string_view TASK = R"((define (problem p) (:domain d)
 (:objects b1 b2 - block)
 (:init (clear b1))
 (:goal (on b1 b2))
 (:metric minimize (total-cost))))";

constexpr std::string_view FULL_DOMAIN = R"((define (domain full)
 (:requirements :typing :probabilistic-effects :conditional-effects
                :derived-predicates :rewards)
 (:types vehicle place - object truck - vehicle)
 (:constants depot - place)
 (:predicates (at ?v - vehicle ?p - place) (road ?p ?q - place) (ready)
              (connected ?p ?q - place))
 (:functions (fuel ?v - vehicle) (reward))
 (:derived (connected ?p ?q - place)
  (or (road ?p ?q) (exists (?r - place) (and (road ?p ?r) (road ?r ?q)))))
 (:action Drive
  :parameters (?t - truck ?from ?to - place)
  :precondition (and (at ?t ?from) (connected ?from ?to)
                     (imply (ready) (not (= ?from ?to))))
  :effect (and (not (at ?t ?from))
               (probabilistic 0.75 (at ?t ?to)
                              1/5 (and (at ?t depot) (increase (reward) 2)))
               (forall (?v - vehicle) (when (at ?v ?to) (not (ready))))
               (decrease (reward) (fuel ?t))))
 (:action wait :effect (probabilistic 1/2 (ready)))))";

constexpr std::string_view FULL_TASK =
    R"((define (problem full-1) (:domain full)
 (:requirements :mdp)
 (:objects t1 - truck a b - place)
 (:init (at t1 a) (road a b) (road b depot) (not (ready)) (= (fuel t1) 3/2)
        (at t1 a))
 (:goal (forall (?t - truck) (at ?t depot)))
 (:goal-reward 10)
 (:metric maximize (reward))))";

// Parses the files and returns the dump of the task or the error message.
std::string
parse(std::string_view domain = DOMAIN, std::string_view task = TASK)
{
    try {
        const translate::pddl::Task parsed_task =
            parse_task(parse_nested_list(domain), parse_nested_list(task));
        std::ostringstream out;
        parsed_task.dump(out);
        return out.str();
    } catch (const ParseError& e) {
        return std::format("{}\n", e.what());
    } catch (const translate::SystemExit& e) {
        return std::format("SystemExit: {}\n", e.what());
    }
}

std::string replace(
    std::string_view text,
    std::string_view old_text,
    std::string_view new_text)
{
    std::string result(text);
    const std::size_t position = result.find(old_text);
    assert(position != std::string::npos);
    assert(result.find(old_text, position + 1) == std::string::npos);
    result.replace(position, old_text.size(), new_text);
    return result;
}

} // namespace

TEST(TranslateParserTests, test_full_task)
{
    EXPECT_EQ(
        parse(FULL_DOMAIN, FULL_TASK),
        R"(Problem full: full-1 [:conditional-effects, :derived-predicates, :mdp, :probabilistic-effects, :rewards, :typing]
Types:
  object
  vehicle
  place
  truck
Objects:
  depot: place
  t1: truck
  a: place
  b: place
Predicates:
  at(?v: vehicle, ?p: place)
  road(?p: place, ?q: place)
  ready()
  connected(?p: place, ?q: place)
  =(?x: object, ?y: object)
Functions:
  fuel(?v: vehicle): number
  reward(): number
Init:
  PNE fuel(t1) := NumericConstant 3/2
  Atom at(t1, a)
  Atom road(a, b)
  Atom road(b, depot)
  Atom =(depot, depot)
  Atom =(t1, t1)
  Atom =(a, a)
  Atom =(b, b)
Goal:
  UniversalCondition ?t: truck
    Atom at(?t, depot)
Goal Reward:
10
Actions:
drive(?t: truck, ?from: place, ?to: place)
Precondition:
  Conjunction
    Atom at(?t, ?from)
    Atom connected(?from, ?to)
    Disjunction
      NegatedAtom ready()
      NegatedAtom =(?from, ?to)
Outcomes:
  Probability: 3/4
    Atom at(?t, ?to)
    NegatedAtom at(?t, ?from)
    forall ?v: vehicle
      if
        Atom at(?v, ?to)
      then
        NegatedAtom ready()
  Probability: 1/5
    Atom at(?t, depot)
    NegatedAtom at(?t, ?from)
    forall ?v1: vehicle
      if
        Atom at(?v1, ?to)
      then
        NegatedAtom ready()
  Probability: 1/20
    NegatedAtom at(?t, ?from)
    forall ?v2: vehicle
      if
        Atom at(?v2, ?to)
      then
        NegatedAtom ready()
Weight:
  Increase
    PNE reward()
    Arith +(Arith *(NumericConstant 3/4, UnaryArith -(PNE fuel(?t))), Arith *(NumericConstant 1/5, Arith +(NumericConstant 2, UnaryArith -(PNE fuel(?t)))), Arith *(NumericConstant 1/20, UnaryArith -(PNE fuel(?t))))
wait()
Precondition:
  Conjunction
Outcomes:
  Probability: 1/2
    Atom ready()
  Probability: 1/2
Weight:
  None
Axioms:
Axiom connected(?p: place, ?q: place)
  Disjunction
    Atom road(?p, ?q)
    ExistentialCondition ?r: place
      Conjunction
        Atom road(?p, ?r)
        Atom road(?r, ?q)
)");
}

TEST(TranslateParserTests, test_condition_errors)
{
    EXPECT_EQ(
        parse(replace(
            DOMAIN,
            ":precondition (clear ?x)",
            ":precondition (holding ?x)")),
        R"(Parsing domain
	->Parsing 1. axiom/action entry
	->Parsing 1. action
	->Parsing action 'a'
	->Parsing precondition
	->Parsing condition
Expected logical operator or predicate name
Got: holding
)");

    EXPECT_EQ(
        parse(replace(DOMAIN, "(clear ?x)\n", "(clear ?x ?x)\n")),
        R"(Parsing domain
	->Parsing 1. axiom/action entry
	->Parsing 1. action
	->Parsing action 'a'
	->Parsing precondition
	->Parsing condition
	->Parsing literal
Predicate 'clear' of arity 1 used with 2 arguments.
Got: ['clear', '?x', '?x']
)");

    EXPECT_EQ(
        parse(replace(
            DOMAIN,
            ":precondition (clear ?x)",
            ":precondition (imply (clear ?x))")),
        R"(Parsing domain
	->Parsing 1. axiom/action entry
	->Parsing 1. action
	->Parsing action 'a'
	->Parsing precondition
	->Parsing condition
'imply' expects exactly two arguments.
Syntax: (imply CONDITION CONDITION)
)");
}

TEST(TranslateParserTests, test_action_errors)
{
    EXPECT_EQ(
        parse(replace(
            DOMAIN,
            R"(
  :precondition (clear ?x)
  :effect (and (not (clear ?x)) (increase (total-cost) 1)))",
            "")),
        R"(Parsing domain
	->Parsing 1. axiom/action entry
	->Parsing 1. action
	->Parsing action 'a'
	->Parsing parameters
Missing fields. Expecting (:action NAME [:parameters PARAMETERS]? [:precondition PRECONDITION]? :effect EFFECT).
)");

    EXPECT_EQ(
        parse(replace(DOMAIN, "(total-cost) 1))", "(total-cost) 1)) :extra")),
        R"(Parsing domain
	->Parsing 1. axiom/action entry
	->Parsing 1. action
	->Parsing action 'a'
Too many fields. Expecting (:action NAME [:parameters PARAMETERS]? [:precondition PRECONDITION]? :effect EFFECT)
)");

    EXPECT_EQ(
        parse(replace(
            DOMAIN,
            "(not (clear ?x))",
            "(probabilistic 2/3 (clear ?x) 1/2 (not (clear ?x)))")),
        R"(Parsing domain
	->Parsing 1. axiom/action entry
	->Parsing 1. action
	->Parsing action 'a'
	->Parsing effect
	->Parsing effect
Total probability is higher than one
Syntax: (probabilistic [PROBABILITY EFFECT]+)
Got: ['probabilistic', '2/3', ['clear', '?x'], '1/2', ['not', ['clear', '?x']]]
)");

    EXPECT_EQ(
        parse(replace(DOMAIN, "(total-cost) 1)", "(total-cost) -1)")),
        R"(Parsing domain
	->Parsing 1. axiom/action entry
	->Parsing 1. action
	->Parsing action 'a'
	->Parsing effect
	->Parsing effect
	->Parsing Assignment
	->Parsing expression
Expression cannot be a negative number
Syntax: POSITIVE_NUMBER or (FUNCTION VARIABLES*)
)");
}

TEST(TranslateParserTests, test_task_errors)
{
    EXPECT_EQ(
        parse(
            replace(
                DOMAIN,
                "(:types block)",
                "(:types block) (:constants b1 - block)"),
            replace(TASK, "b1 b2 - block", "b1 b2 b2 - block")),
        R"(
error: duplicate object 'b1'
error: duplicate object 'b2'
please check :constants and :objects definitions
)");

    EXPECT_EQ(
        parse(DOMAIN, replace(TASK, "b1 b2 - block", "b1 b2 -")),
        R"(Parsing task
	->Parsing objects
	->Parsing typed list
	->Parsing 1. group of typed list
Type missing after '-'.
Got: ['b1', 'b2', '-']
)");

    EXPECT_EQ(
        parse(DOMAIN, replace(TASK, "(:domain d)", "(:domain e)")),
        R"(
The domain name specified by the task (e) does not match the name specified by the domain file (d).
)");

    EXPECT_EQ(
        parse(
            DOMAIN,
            replace(
                TASK,
                "(:metric minimize (total-cost))",
                "(:metric minimize total-cost)")),
        R"(Parsing task
	->Parsing metric
Invalid metric definition.
Syntax: (:metric {minimize,maximize} {(total-cost),(reward)})
Got: [':metric', 'minimize', 'total-cost']
)");

    EXPECT_EQ(
        parse(DOMAIN, replace(TASK, " (:metric minimize (total-cost))", "")),
        R"(Parsing task
Missing metric definition.
Syntax: (:metric {minimize,maximize} {(total-cost),(reward)})
)");

    EXPECT_EQ(
        parse(
            DOMAIN,
            replace(
                TASK,
                "(:goal (on b1 b2))",
                "(:goal (on b1 b2)) (:goal-reward 3)")),
        R"(Parsing task
Goal reward construct requires :rewards PPDDL requirement.
)");
}

TEST(TranslateParserTests, test_init_errors)
{
    EXPECT_EQ(
        parse(
            DOMAIN,
            replace(TASK, "(clear b1)", "(clear b1) (not (clear b1))")),
        R"(Parsing task
	->Parsing 2. element in init block
Error in initial state specification
Reason: Atom clear(b1) is true and false.
)");

    EXPECT_EQ(
        parse(
            replace(DOMAIN, "(:predicates", "(:functions (w ?x)) (:predicates"),
            replace(
                TASK,
                "(clear b1)",
                "(clear b1) (= (w b1) 1) (= (w b1) 2)")),
        R"(Parsing task
	->Parsing 3. element in init block
Error in initial state specification
Reason: conflicting assignment for PNE w(b1).
)");
}

TEST(TranslateParserTests, test_lisp_errors)
{
    EXPECT_EQ(parse(DOMAIN.substr(0, DOMAIN.size() - 1)), "Missing ')'\n");
    EXPECT_EQ(parse(std::format("{} x", DOMAIN)), "Unexpected token: x.\n");
    EXPECT_EQ(
        parse(std::format("define {}", DOMAIN)),
        "Expected '(', got define.\n");
    EXPECT_EQ(
        parse("(define ; comment \xe9\n (x\xe9))"),
        "Non-ASCII character outside comment:  (x\xc3\xa9)\n");
}

TEST(TranslateParserTests, test_lisp_tokens)
{
    const LispList list = parse_nested_list("(A ?b;c\r(d?E)\r\n)");
    EXPECT_EQ(to_python_str(LispItem{list}), "['a', '?b', ['d', '?e']]");
}

/*
  The Python parser fails for the following inputs or does not reject them,
  so the expected texts are not from Python.
*/

TEST(TranslateParserTests, test_errors_where_python_fails)
{
    EXPECT_EQ(
        parse(replace(DOMAIN, ":typing", ":typing :fluents")),
        R"(Parsing domain
	->Parsing requirements
Error in requirements.
Reason: Unknown requirement ':fluents'.
)");

    EXPECT_EQ(
        parse(DOMAIN, replace(TASK, "b1 b2 - block", "b1 b2 - (either block)")),
        R"(Parsing task
	->Parsing objects
	->Parsing typed list
	->Parsing 1. group of typed list
Either types are not supported.
Got: ['either', 'block']
)");

    EXPECT_EQ(
        parse(replace(DOMAIN, "(total-cost) 1)", "(total-cost) 1/0)")),
        R"(Parsing domain
	->Parsing 1. axiom/action entry
	->Parsing 1. action
	->Parsing action 'a'
	->Parsing effect
	->Parsing effect
	->Parsing Assignment
	->Parsing expression
Invalid number.
Reason: Fraction(1, 0)
Got: 1/0
)");

    EXPECT_EQ(
        parse(replace(
            DOMAIN,
            "(not (clear ?x))",
            "(probabilistic x (clear ?x))")),
        R"(Parsing domain
	->Parsing 1. axiom/action entry
	->Parsing 1. action
	->Parsing action 'a'
	->Parsing effect
	->Parsing effect
Invalid probability.
Reason: Invalid literal for Fraction: 'x'
Got: x
)");

    EXPECT_EQ(
        parse(DOMAIN, replace(TASK, "(clear b1)", "(clear (b1))")),
        R"(Parsing task
	->Parsing 1. element in init block
Argument of predicate 'clear' is expected to be a word.
Got: ['b1']
)");

    EXPECT_EQ(
        parse(DOMAIN, replace(TASK, "(clear b1)", "(= (w b1) 1/0)")),
        R"(Parsing task
	->Parsing 1. element in init block
Error in initial state specification
Reason: Fraction(1, 0).
)");
}
