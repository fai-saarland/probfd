#include <gtest/gtest.h>

#include "translate/instantiation/instantiate.h"
#include "translate/instantiation/pddl_to_prolog.h"
#include "translate/normalize.h"

#include "translate/parser/lisp_parser.h"
#include "translate/parser/parsing_functions.h"

#include "translate/pddl/tasks.h"

#include "translate/common/system_exit.h"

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

constexpr std::string_view DOMAIN = R"((define (domain g)
 (:requirements :typing :adl :derived-predicates :probabilistic-effects)
 (:types block)
 (:constants c - block)
 (:predicates (p ?x - block) (q ?x ?y - block) (r) (s) (d ?x - block))
 (:functions (w ?x - block))
 (:derived (d ?x - block) (and (p ?x) (not (r))))
 (:action a :parameters (?x ?y - block)
  :precondition (and (p ?x) (q ?x ?x) (not (= ?x ?y)))
  :effect (and (q ?y ?x) (not (p ?x))
               (forall (?z - block) (when (p ?z) (q ?z ?y)))
               (forall (?v - block) (q ?v ?v))
               (increase (total-cost) (w ?x))))
 (:action b :effect (probabilistic 1/2 (r) 1/4 (and (s) (not (r)))))))";

constexpr std::string_view TASK = R"((define (problem t) (:domain g)
 (:objects b1 b2 - block)
 (:init (p b1) (q b1 b1) (= (w b1) 2) (= (w b2) 3) (= (w c) 1))
 (:goal (and (d b1) (s)))
 (:metric minimize (total-cost))))";

pddl::Task normalized_task(std::string_view domain, std::string_view task)
{
    pddl::Task parsed_task = parser::parse_task(
        parser::parse_nested_list(domain),
        parser::parse_nested_list(task));
    normalize(parsed_task, false);
    return parsed_task;
}

// Returns the dump of the instantiated task or the error message.
std::string explore_task(std::string_view domain, std::string_view task)
{
    try {
        const pddl::Task normalized = normalized_task(domain, task);
        std::ostringstream out;
        instantiation::explore(normalized).dump(out, normalized);
        return out.str();
    } catch (const common::SystemExit& e) {
        return std::format("SystemExit: {}\n", e.what());
    }
}

} // namespace

TEST(TranslateInstantiateTests, test_datalog_program)
{
    std::ostringstream out;
    instantiation::translate_to_prolog(normalized_task(DOMAIN, TASK)).dump(out);
    EXPECT_EQ(out.str(), R"(Atom =(b1, b1).
Atom =(b2, b2).
Atom =(c, c).
Atom @object(b1).
Atom @object(b2).
Atom @object(c).
Atom p(b1).
Atom q(b1, b1).
Atom type@block(b1).
Atom type@block(b2).
Atom type@block(c).
Atom type@object(b1).
Atom type@object(b2).
Atom type@object(c).
Atom <Action 'b'>().
join Atom p$2(?x) :- Atom q(?x, ?x@0), Atom =(?x, ?x@0).
join Atom p$3(?x) :- Atom type@block(?x), Atom p(?x).
join Atom p$0(?x) :- Atom p$3(?x), Atom p$2(?x).
project Atom p$1(?y) :- Atom type@block(?y).
product Atom <Action 'a'>(?x, ?y) :- Atom p$0(?x), Atom p$1(?y).
project Atom q(?y, ?x) :- Atom <Action 'a'>(?x, ?y).
project Atom p$5(?z) :- Atom p(?z).
project Atom p$6(?y) :- Atom <Action 'a'>(?x, ?y).
product Atom q(?z, ?y) :- Atom p$5(?z), Atom p$6(?y).
join Atom p$7(?v, ?v@0) :- Atom @object(?v), Atom =(?v, ?v@0).
project Atom p$8() :- Atom <Action 'a'>(?x, ?y).
product Atom q(?v, ?v@0) :- Atom p$7(?v, ?v@0), Atom p$8().
project Atom r() :- Atom <Action 'b'>().
project Atom s() :- Atom <Action 'b'>().
join Atom <Axiom 'd'>(?x) :- Atom p(?x), Atom type@block(?x).
project Atom d(?x) :- Atom <Axiom 'd'>(?x).
product Atom @goal-reachable() :- Atom d(b1), Atom s().
)");
}

TEST(TranslateInstantiateTests, test_explore)
{
    EXPECT_EQ(
        explore_task(DOMAIN, TASK),
        R"(goal relaxed reachable: True
11 atoms:
  Atom d(b1)
  Atom p(b1)
  Atom q(b1, b1)
  Atom q(b1, b2)
  Atom q(b1, c)
  Atom q(b2, b1)
  Atom q(b2, b2)
  Atom q(c, b1)
  Atom q(c, c)
  Atom r()
  Atom s()

3 actions:
(b )
PROBABILITY: 1/2
  ADD:  -> Atom r()
PROBABILITY: 1/4
  ADD:  -> Atom s()
  DEL:  -> Atom r()
PROBABILITY: 1/4
weight: 0

(a b1 b2)
PRE: Atom p(b1)
PRE: Atom q(b1, b1)
PROBABILITY: 1
  ADD:  -> Atom q(b2, b1)
  ADD: Atom p(b1) -> Atom q(b1, b2)
  ADD:  -> Atom q(c, c)
  ADD:  -> Atom q(b1, b1)
  ADD:  -> Atom q(b2, b2)
  DEL:  -> Atom p(b1)
weight: 2

(a b1 c)
PRE: Atom p(b1)
PRE: Atom q(b1, b1)
PROBABILITY: 1
  ADD:  -> Atom q(c, b1)
  ADD: Atom p(b1) -> Atom q(b1, c)
  ADD:  -> Atom q(c, c)
  ADD:  -> Atom q(b1, b1)
  ADD:  -> Atom q(b2, b2)
  DEL:  -> Atom p(b1)
weight: 2


1 axioms:
(d b1)
PRE: Atom p(b1)
PRE: NegatedAtom r()
EFF: Atom d(b1)

reachable action parameters:
)"
        // An action without parameters ends with a space.
        "b: \n"
        "a: b1 b1; b1 b2; b1 c\n");
}

/*
  The following inputs test extensions of the input language, so their
  expected texts are not reference output.
*/

TEST(TranslateInstantiateTests, test_deterministic_decrease)
{
    constexpr std::string_view domain = R"((define (domain d)
 (:requirements :rewards)
 (:predicates (r) (s))
 (:action a :precondition (s) :effect (and (r) (decrease (reward) 5)))))";
    constexpr std::string_view task = R"((define (problem p) (:domain d)
 (:init (s))
 (:goal (r))
 (:metric maximize (reward))))";

    EXPECT_EQ(
        explore_task(domain, task),
        R"(goal relaxed reachable: True
1 atoms:
  Atom r()

1 actions:
(a )
PROBABILITY: 1
  ADD:  -> Atom r()
weight: -5


0 axioms:
reachable action parameters:
)"
        "a: \n");
}

TEST(TranslateInstantiateTests, test_missing_function_value)
{
    std::string task(TASK);
    task.replace(task.find(" (= (w b1) 2)"), 13, "");
    EXPECT_EQ(
        explore_task(DOMAIN, task),
        "SystemExit: Could not find instantiation for PNE: 'PNE w(b1)'\n");
}
