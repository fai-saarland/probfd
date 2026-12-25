#include <gtest/gtest.h>

#include "translate/fact_groups.h"
#include "translate/instantiate.h"
#include "translate/normalize.h"
#include "translate/options.h"
#include "translate/python_random.h"

#include "translate/pddl_parser/lisp_parser.h"
#include "translate/pddl_parser/parsing_functions.h"

#include "translate/pddl/tasks.h"

#include <cstddef>
#include <cstdint>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

/*
  The expected random numbers are the output of Python's random module, and
  the other expected values are the reference output of the translator for
  the same files.
*/

using namespace translate;

namespace {

constexpr std::string_view DOMAIN = R"((define (domain fg)
 (:requirements :typing :adl :probabilistic-effects)
 (:types loc obj)
 (:predicates (at ?o - obj ?l - loc) (road ?a ?b - loc) (holding ?o - obj)
              (free) (flag ?l - loc))
 (:action move :parameters (?o - obj ?a ?b - loc)
  :precondition (and (at ?o ?a) (road ?a ?b))
  :effect (probabilistic 1/2 (and (at ?o ?b) (not (at ?o ?a)))))
 (:action pick :parameters (?o - obj ?l - loc)
  :precondition (and (at ?o ?l) (free))
  :effect (and (holding ?o) (not (at ?o ?l)) (not (free))))
 (:action drop :parameters (?o - obj ?l - loc)
  :precondition (holding ?o)
  :effect (and (at ?o ?l) (free) (not (holding ?o))
               (forall (?m - loc) (when (flag ?m) (not (flag ?m))))))
 (:action mark :parameters (?l - loc) :effect (flag ?l))
 (:action swap :parameters (?o ?p - obj ?a ?b - loc)
  :precondition (and (at ?o ?b) (at ?p ?a))
  :effect (and (at ?o ?a) (at ?p ?b) (not (at ?o ?b)) (not (at ?p ?a))))))";

constexpr std::string_view TASK = R"((define (problem t) (:domain fg)
 (:objects l1 l2 l3 - loc o1 o2 - obj)
 (:init (at o1 l1) (at o2 l2) (free) (road l1 l2) (road l2 l3) (road l3 l3))
 (:goal (and (at o1 l3) (holding o2)))
 (:metric minimize (total-cost))))";

std::string compute_fact_groups(bool use_partial_encoding)
{
    pddl::Task task = pddl_parser::parse_task(
        pddl_parser::parse_nested_list(DOMAIN),
        pddl_parser::parse_nested_list(TASK));
    normalize(task, false);
    const InstantiatedTask instantiated_task = explore(task);
    Options options;
    options.use_partial_encoding = use_partial_encoding;
    std::ostringstream out;
    compute_groups(task, instantiated_task, options).dump(out);
    return out.str();
}

} // namespace

TEST(TranslateFactGroupsTests, test_python_random)
{
    PythonRandom random(314159);
    std::vector<std::uint32_t> numbers;
    for (int i = 0; i != 3; ++i) {
        numbers.push_back(random.next());
    }
    EXPECT_EQ(
        numbers,
        (std::vector<std::uint32_t>{826'196'214,
                                    1'180'060'831,
                                    1'231'978'967}));

    PythonRandom other(314159);
    std::vector<std::size_t> values;
    for (const std::size_t stop : {1, 2, 3, 7, 10, 100, 1000, 65537, 5, 5}) {
        values.push_back(other.randrange(stop));
    }
    EXPECT_EQ(
        values,
        (std::vector<std::size_t>{0, 1, 1, 0, 1, 73, 313, 40546, 4, 1}));
}

TEST(TranslateFactGroupsTests, test_partial_encoding)
{
    EXPECT_EQ(compute_fact_groups(true), R"(6 groups:
[Atom at(o1, l1), Atom at(o1, l2), Atom at(o1, l3), Atom holding(o1)]
[Atom at(o2, l1), Atom at(o2, l2), Atom at(o2, l3), Atom holding(o2)]
[Atom flag(l1)]
[Atom flag(l2)]
[Atom flag(l3)]
[Atom free()]
6 mutex groups:
[Atom at(o1, l1), Atom at(o1, l2), Atom at(o1, l3), Atom holding(o1)]
[Atom at(o2, l1), Atom at(o2, l2), Atom at(o2, l3), Atom holding(o2)]
[Atom free(), Atom holding(o1), Atom holding(o2)]
[Atom flag(l1)]
[Atom flag(l2)]
[Atom flag(l3)]
translation key:
[Atom at(o1, l1), Atom at(o1, l2), Atom at(o1, l3), Atom holding(o1), <none of those>]
[Atom at(o2, l1), Atom at(o2, l2), Atom at(o2, l3), Atom holding(o2), <none of those>]
[Atom flag(l1), NegatedAtom flag(l1)]
[Atom flag(l2), NegatedAtom flag(l2)]
[Atom flag(l3), NegatedAtom flag(l3)]
[Atom free(), NegatedAtom free()]
)");
}

TEST(TranslateFactGroupsTests, test_full_encoding)
{
    EXPECT_EQ(compute_fact_groups(false), R"(6 groups:
[Atom at(o1, l1), Atom at(o1, l2), Atom at(o1, l3), Atom holding(o1)]
[Atom at(o2, l1), Atom at(o2, l2), Atom at(o2, l3), Atom holding(o2)]
[Atom flag(l1)]
[Atom flag(l2)]
[Atom flag(l3)]
[Atom free(), Atom holding(o1), Atom holding(o2)]
6 mutex groups:
[Atom at(o1, l1), Atom at(o1, l2), Atom at(o1, l3), Atom holding(o1)]
[Atom at(o2, l1), Atom at(o2, l2), Atom at(o2, l3), Atom holding(o2)]
[Atom free(), Atom holding(o1), Atom holding(o2)]
[Atom flag(l1)]
[Atom flag(l2)]
[Atom flag(l3)]
translation key:
[Atom at(o1, l1), Atom at(o1, l2), Atom at(o1, l3), Atom holding(o1), <none of those>]
[Atom at(o2, l1), Atom at(o2, l2), Atom at(o2, l3), Atom holding(o2), <none of those>]
[Atom flag(l1), NegatedAtom flag(l1)]
[Atom flag(l2), NegatedAtom flag(l2)]
[Atom flag(l3), NegatedAtom flag(l3)]
[Atom free(), Atom holding(o1), Atom holding(o2), <none of those>]
)");
}
