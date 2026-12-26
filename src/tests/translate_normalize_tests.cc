#include <gtest/gtest.h>

#include "translate/normalize.h"

#include "translate/pddl_parser/lisp_parser.h"
#include "translate/pddl_parser/parsing_functions.h"

#include "translate/pddl/tasks.h"

#include "translate/common/system_exit.h"

#include <cassert>
#include <format>
#include <sstream>
#include <string>
#include <string_view>

/*
  The expected texts are the reference output of the translator for the
  same files, except where the tests say otherwise.
*/

using namespace translate;

namespace {

constexpr std::string_view DOMAIN = R"((define (domain n)
 (:requirements :typing :adl :derived-predicates)
 (:types block)
 (:constants c - block)
 (:predicates (p ?x - block) (q ?x ?y - block) (r) (d ?x - block))
 (:derived (d ?x - block)
  (or (p ?x)
      (exists (?y - block)
       (and (q ?x ?y) (forall (?z - block) (q ?y ?z))))))
 (:action a :parameters (?x - block)
  :precondition (and (or (p ?x) (r)) (exists (?y - block) (q ?x ?y))
                     (forall (?z - block) (or (p ?z) (q ?x ?z))))
  :effect (and (not (p ?x))
               (when (exists (?w - block) (q ?w ?x)) (r))
               (when (forall (?v - block) (p ?v)) (p c))))
 (:action b :precondition (forall (?z - block) (p ?z)) :effect (r))
 (:action e :precondition (forall (?z - block) (p ?z)) :effect (not (r)))))";

constexpr std::string_view TASK = R"((define (problem t) (:domain n)
 (:objects b1 b2 - block)
 (:init (p b1))
 (:goal (or (r) (forall (?x - block) (p ?x))))
 (:metric minimize (total-cost))))";

// Normalizes the task and returns its dump or the error message.
std::string normalize_task(
    std::string_view domain,
    std::string_view task,
    bool enumerate_forall = false)
{
    try {
        pddl::Task parsed_task = pddl_parser::parse_task(
            pddl_parser::parse_nested_list(domain),
            pddl_parser::parse_nested_list(task));
        normalize(parsed_task, enumerate_forall);
        std::ostringstream out;
        parsed_task.dump(out);
        return out.str();
    } catch (const common::SystemExit& e) {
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

TEST(TranslateNormalizeTests, test_normalize)
{
    EXPECT_EQ(
        normalize_task(DOMAIN, TASK),
        R"(Problem n: t [:adl, :derived-predicates, :typing]
Types:
  object
  block
Objects:
  c: block
  b1: block
  b2: block
Predicates:
  p(?x: block)
  q(?x: block, ?y: block)
  r()
  d(?x: block)
  =(?x: object, ?y: object)
  new-axiom@0(?x: block)
  new-axiom@1()
  new-axiom@2()
  new-axiom@3(?y: block)
  new-axiom@4()
  new-axiom@5()
Functions:
Init:
  Atom p(b1)
  Atom =(c, c)
  Atom =(b1, b1)
  Atom =(b2, b2)
Goal:
  Atom new-axiom@5()
Actions:
b()
Precondition:
  NegatedAtom new-axiom@2()
Outcomes:
  Probability: 1
    Atom r()
Weight:
  None
e()
Precondition:
  NegatedAtom new-axiom@2()
Outcomes:
  Probability: 1
    NegatedAtom r()
Weight:
  None
a_DNFID_1(?x: block, ?y: block)
Precondition:
  Conjunction
    NegatedAtom new-axiom@0(?x)
    Atom p(?x)
    Atom q(?x, ?y)
Outcomes:
  Probability: 1
    NegatedAtom p(?x)
    forall ?w: block
      if
        Atom q(?w, ?x)
      then
        Atom r()
    if
      NegatedAtom new-axiom@1()
    then
      Atom p(c)
Weight:
  None
a_DNFID_2(?x: block, ?y: block)
Precondition:
  Conjunction
    NegatedAtom new-axiom@0(?x)
    Atom r()
    Atom q(?x, ?y)
Outcomes:
  Probability: 1
    NegatedAtom p(?x)
    forall ?w: block
      if
        Atom q(?w, ?x)
      then
        Atom r()
    if
      NegatedAtom new-axiom@1()
    then
      Atom p(c)
Weight:
  None
Axioms:
Axiom new-axiom@0(?x: block)
  Conjunction
    NegatedAtom p(?z)
    NegatedAtom q(?x, ?z)
Axiom new-axiom@1()
  NegatedAtom p(?v)
Axiom new-axiom@2()
  NegatedAtom p(?z)
Axiom new-axiom@3(?y: block)
  NegatedAtom q(?y, ?z)
Axiom new-axiom@4()
  NegatedAtom p(?x)
Axiom d(?x: block)
  Atom p(?x)
Axiom d(?x: block)
  Conjunction
    Atom q(?x, ?y)
    NegatedAtom new-axiom@3(?y)
Axiom new-axiom@5()
  Atom r()
Axiom new-axiom@5()
  NegatedAtom new-axiom@4()
)");
}

TEST(TranslateNormalizeTests, test_enumerate_forall)
{
    constexpr std::string_view domain = R"((define (domain n)
 (:requirements :typing :adl)
 (:types block)
 (:predicates (p ?x - block) (q ?x ?y - block) (r))
 (:action a :parameters (?x - block)
  :precondition (forall (?y - block) (or (p ?y) (q ?x ?y)))
  :effect (when (forall (?y - block) (p ?y)) (r)))))";
    constexpr std::string_view task = R"((define (problem t) (:domain n)
 (:objects b1 b2 - block)
 (:init (p b1))
 (:goal (forall (?x - block) (p ?x)))
 (:metric minimize (total-cost))))";

    EXPECT_EQ(
        normalize_task(domain, task, true),
        R"(Problem n: t [:adl, :typing]
Types:
  object
  block
Objects:
  b1: block
  b2: block
Predicates:
  p(?x: block)
  q(?x: block, ?y: block)
  r()
  =(?x: object, ?y: object)
  new-axiom@0()
Functions:
Init:
  Atom p(b1)
  Atom =(b1, b1)
  Atom =(b2, b2)
Goal:
  Conjunction
    Atom p(b1)
    Atom p(b2)
Actions:
a_DNFID_1(?x: block)
Precondition:
  Conjunction
    Atom p(b2)
    Atom p(b1)
Outcomes:
  Probability: 1
    if
      NegatedAtom new-axiom@0()
    then
      Atom r()
Weight:
  None
a_DNFID_2(?x: block)
Precondition:
  Conjunction
    Atom p(b2)
    Atom q(?x, b1)
Outcomes:
  Probability: 1
    if
      NegatedAtom new-axiom@0()
    then
      Atom r()
Weight:
  None
a_DNFID_3(?x: block)
Precondition:
  Conjunction
    Atom q(?x, b2)
    Atom p(b1)
Outcomes:
  Probability: 1
    if
      NegatedAtom new-axiom@0()
    then
      Atom r()
Weight:
  None
a_DNFID_4(?x: block)
Precondition:
  Conjunction
    Atom q(?x, b2)
    Atom q(?x, b1)
Outcomes:
  Probability: 1
    if
      NegatedAtom new-axiom@0()
    then
      Atom r()
Weight:
  None
Axioms:
Axiom new-axiom@0()
  NegatedAtom p(?y1)
)");
}

TEST(TranslateNormalizeTests, test_derived_predicate_errors)
{
    EXPECT_EQ(
        normalize_task(DOMAIN, replace(TASK, "(p b1)", "(p b1) (d b2)")),
        "SystemExit: error: derived predicate 'd' appears in :init fact "
        "'Atom d(b2)'\n");
    EXPECT_EQ(
        normalize_task(replace(DOMAIN, ":effect (r))", ":effect (d c))"), TASK),
        "SystemExit: error: derived predicate 'd' appears in effect of "
        "action 'b'\n");
}

/*
  The following inputs test extensions of the input language, so their
  expected texts are not reference output.
*/

TEST(TranslateNormalizeTests, test_disjunctive_effect_condition)
{
    constexpr std::string_view domain = R"((define (domain n)
 (:requirements :typing :adl)
 (:types block)
 (:predicates (p ?x - block) (q ?x ?y - block) (r))
 (:action a :parameters (?x - block)
  :effect (and (when (or (p ?x) (r)) (q ?x ?x)) (not (r))))))";
    constexpr std::string_view task = R"((define (problem t) (:domain n)
 (:objects b1 - block)
 (:init (p b1))
 (:goal (r))
 (:metric minimize (total-cost))))";

    EXPECT_EQ(normalize_task(domain, task), R"(Problem n: t [:adl, :typing]
Types:
  object
  block
Objects:
  b1: block
Predicates:
  p(?x: block)
  q(?x: block, ?y: block)
  r()
  =(?x: object, ?y: object)
Functions:
Init:
  Atom p(b1)
  Atom =(b1, b1)
Goal:
  Atom r()
Actions:
a(?x: block)
Precondition:
  Conjunction
Outcomes:
  Probability: 1
    NegatedAtom r()
    if
      Atom p(?x)
    then
      Atom q(?x, ?x)
    if
      Atom r()
    then
      Atom q(?x, ?x)
Weight:
  None
)");
}

TEST(TranslateNormalizeTests, test_undeclared_errors)
{
    EXPECT_EQ(
        normalize_task(
            replace(
                DOMAIN,
                "(forall (?z - block) (p ?z)) :effect (r)",
                "(forall (?z - block) (q ?z ?u)) :effect (r)"),
            TASK),
        "SystemExit: error: variable '?u' is not declared\n");
    EXPECT_EQ(
        normalize_task(
            DOMAIN,
            replace(TASK, "b1 b2 - block", "b1 b2 - box"),
            true),
        "SystemExit: error: object 'b1' has undeclared type 'box'\n");
}
