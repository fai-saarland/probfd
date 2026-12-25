#include <gtest/gtest.h>

#include "translate/budget_compilation.h"
#include "translate/discount_compilation.h"
#include "translate/fact_groups.h"
#include "translate/instantiate.h"
#include "translate/normalize.h"
#include "translate/options.h"
#include "translate/python_int_set.h"
#include "translate/sas_tasks.h"
#include "translate/sccs.h"
#include "translate/simplify.h"
#include "translate/system_exit.h"
#include "translate/translate_to_sas.h"
#include "translate/variable_order.h"

#include "translate/pddl_parser/lisp_parser.h"
#include "translate/pddl_parser/parsing_functions.h"

#include "translate/pddl/tasks.h"

#include <sstream>
#include <string>
#include <string_view>
#include <vector>

/*
  The expected values are the reference output of the translator and the
  results of Python 3.12 for the same operations.
*/

using namespace translate;

namespace {

enum class Op { ADD, REMOVE, POP, INTERSECT_RANGE };

struct Operation {
    Op op;

    // The key, or the size of the range.
    int value;

    // The value removed from the range.
    int removed = 0;
};

struct SetCase {
    std::vector<Operation> operations;
    std::vector<int> elements;
};

/*
  A task with a variable v0, a derived variable v1 and the operators
  (a) with cost 2 and two outcomes, one with a conditional effect, and (b)
  with cost 0.
*/
SASTask make_compilation_task(Rational cost_of_a = 2)
{
    std::vector<SASOperator> operators;
    operators.emplace_back(
        "(b)",
        std::vector<VarValPair>{},
        std::vector<SASOutcome>{SASOutcome(1, {{{0, 1}, {}}})},
        0);
    operators.emplace_back(
        "(a)",
        std::vector<VarValPair>{{0, 1}},
        std::vector<SASOutcome>{
            SASOutcome(Rational(1, 2), {{{0, 0}, {}}}),
            SASOutcome(Rational(1, 2), {{{0, 0}, {{1, 0}}}})},
        cost_of_a);
    std::vector<SASAxiom> axioms;
    axioms.emplace_back(std::vector<VarValPair>{{0, 0}}, VarValPair{1, 1});
    return SASTask(
        SASVariables{.ranges = {2, 2},
                     .axiom_layers = {-1, 0},
                     .value_names = {{"Atom p()", "NegatedAtom p()"},
                                     {"Atom q()", "NegatedAtom q()"}}},
        {SASMutexGroup({{0, 0}, {0, 1}})},
        SASInit{.values = {1, 0}},
        SASGoal({{0, 0}}),
        std::nullopt,
        std::move(operators),
        std::move(axioms),
        pddl::Metric::MINIMIZE,
        false);
}

struct ExpectedOutcome {
    Rational probability;
    std::vector<SASEffect> cond_eff;
};

void expect_operator(
    const SASOperator& op,
    std::string_view name,
    const std::vector<VarValPair>& precondition,
    const std::vector<ExpectedOutcome>& outcomes,
    Rational cost)
{
    EXPECT_EQ(op.name, name);
    EXPECT_EQ(op.precondition, precondition) << name;
    ASSERT_EQ(op.outcomes.size(), outcomes.size()) << name;
    for (std::size_t i = 0; i < outcomes.size(); ++i) {
        EXPECT_EQ(op.outcomes[i].probability, outcomes[i].probability) << name;
        EXPECT_EQ(op.outcomes[i].cond_eff, outcomes[i].cond_eff) << name;
    }
    EXPECT_EQ(op.cost, cost) << name;
}

constexpr std::string_view DOMAIN = R"((define (domain sas)
 (:requirements :typing :adl :probabilistic-effects :derived-predicates :action-costs)
 (:types loc)
 (:predicates (at ?l - loc) (road ?a ?b - loc) (visited ?l - loc) (safe ?l - loc)
              (ok ?l - loc) (broken))
 (:functions (total-cost) - number)
 (:derived (ok ?l - loc) (or (visited ?l) (safe ?l)))
 (:action move :parameters (?a ?b - loc)
  :precondition (and (at ?a) (road ?a ?b) (not (broken)))
  :effect (probabilistic 3/4 (and (at ?b) (not (at ?a)) (visited ?b))
                         1/4 (and (broken) (when (not (safe ?a)) (not (visited ?a))))))
 (:action repair :parameters (?l - loc)
  :precondition (and (at ?l) (broken) (not (ok ?l)))
  :effect (and (not (broken)) (increase (total-cost) 2)))))";

constexpr std::string_view TASK = R"((define (problem t) (:domain sas)
 (:objects l1 l2 l3 - loc)
 (:init (at l1) (visited l1) (road l1 l2) (road l2 l3) (road l3 l1) (safe l2)
        (= (total-cost) 0))
 (:goal (and (at l3) (ok l1) (not (broken))))
 (:metric minimize (total-cost))))";

// Random operations on Python sets and the order of their final elements.
const std::vector<SetCase> SET_CASES = {
    // Case 0.
    {
        {{Op::ADD, 4},
         {Op::ADD, 1},
         {Op::ADD, 17},
         {Op::ADD, 18},
         {Op::ADD, 16},
         {Op::ADD, 2},
         {Op::ADD, 2},
         {Op::ADD, 17},
         {Op::ADD, 18},
         {Op::ADD, 7},
         {Op::ADD, 18},
         {Op::POP, 1},
         {Op::ADD, 12},
         {Op::ADD, 7},
         {Op::ADD, 4},
         {Op::ADD, 4},
         {Op::ADD, 18},
         {Op::ADD, 5},
         {Op::ADD, 18},
         {Op::ADD, 11},
         {Op::ADD, 2},
         {Op::ADD, 19},
         {Op::ADD, 17},
         {Op::ADD, 10},
         {Op::ADD, 14},
         {Op::ADD, 7},
         {Op::REMOVE, 19},
         {Op::REMOVE, 4},
         {Op::ADD, 16},
         {Op::ADD, 10},
         {Op::REMOVE, 11},
         {Op::ADD, 2},
         {Op::ADD, 13},
         {Op::ADD, 10},
         {Op::ADD, 15},
         {Op::ADD, 2},
         {Op::REMOVE, 17},
         {Op::REMOVE, 13},
         {Op::ADD, 11},
         {Op::ADD, 18},
         {Op::REMOVE, 5},
         {Op::REMOVE, 12},
         {Op::ADD, 2},
         {Op::ADD, 9},
         {Op::ADD, 14},
         {Op::ADD, 12},
         {Op::POP, 2},
         {Op::ADD, 14},
         {Op::ADD, 19},
         {Op::ADD, 1},
         {Op::ADD, 9},
         {Op::ADD, 7},
         {Op::ADD, 15},
         {Op::ADD, 14},
         {Op::ADD, 8},
         {Op::POP, 7},
         {Op::REMOVE, 16},
         {Op::ADD, 13},
         {Op::INTERSECT_RANGE, 108, 29},
         {Op::ADD, 5},
         {Op::ADD, 7},
         {Op::ADD, 18},
         {Op::ADD, 9},
         {Op::ADD, 13},
         {Op::ADD, 19},
         {Op::ADD, 4},
         {Op::REMOVE, 12},
         {Op::INTERSECT_RANGE, 66, 58},
         {Op::POP, 8},
         {Op::REMOVE, 18}},
        {1, 4, 5, 7, 9, 10, 11, 13, 14, 15, 19},
    },
    // Case 1.
    {
        {{Op::ADD, 50},
         {Op::ADD, 50},
         {Op::ADD, 81},
         {Op::ADD, 24},
         {Op::ADD, 26},
         {Op::ADD, 14},
         {Op::ADD, 6},
         {Op::ADD, 72},
         {Op::ADD, 12},
         {Op::POP, 6},
         {Op::ADD, 9},
         {Op::POP, 72},
         {Op::ADD, 19},
         {Op::ADD, 44},
         {Op::ADD, 60},
         {Op::ADD, 108},
         {Op::ADD, 59},
         {Op::ADD, 39},
         {Op::ADD, 13},
         {Op::REMOVE, 60},
         {Op::ADD, 106},
         {Op::REMOVE, 44},
         {Op::ADD, 67},
         {Op::ADD, 88},
         {Op::ADD, 3},
         {Op::REMOVE, 50},
         {Op::INTERSECT_RANGE, 71, 33},
         {Op::ADD, 116},
         {Op::ADD, 98},
         {Op::ADD, 69},
         {Op::REMOVE, 19},
         {Op::ADD, 78},
         {Op::REMOVE, 98},
         {Op::POP, 9},
         {Op::REMOVE, 39},
         {Op::REMOVE, 14},
         {Op::ADD, 63},
         {Op::ADD, 3},
         {Op::INTERSECT_RANGE, 95, 60},
         {Op::ADD, 88},
         {Op::ADD, 44},
         {Op::ADD, 119},
         {Op::REMOVE, 44},
         {Op::INTERSECT_RANGE, 106, 10},
         {Op::ADD, 29},
         {Op::ADD, 43},
         {Op::ADD, 79},
         {Op::INTERSECT_RANGE, 60, 30},
         {Op::POP, 43},
         {Op::ADD, 82},
         {Op::ADD, 84},
         {Op::ADD, 49},
         {Op::REMOVE, 24},
         {Op::ADD, 22},
         {Op::ADD, 81},
         {Op::ADD, 102},
         {Op::POP, 12},
         {Op::REMOVE, 81},
         {Op::ADD, 10},
         {Op::REMOVE, 13},
         {Op::INTERSECT_RANGE, 63, 9},
         {Op::ADD, 59},
         {Op::REMOVE, 10},
         {Op::ADD, 76},
         {Op::INTERSECT_RANGE, 104, 19},
         {Op::ADD, 16},
         {Op::ADD, 102},
         {Op::INTERSECT_RANGE, 73, 67},
         {Op::REMOVE, 16},
         {Op::ADD, 111}},
        {3, 111, 49, 22, 26, 59, 29},
    },
    // Case 2.
    {
        {{Op::ADD, 6},
         {Op::ADD, 6},
         {Op::ADD, 7},
         {Op::REMOVE, 7},
         {Op::ADD, 13},
         {Op::REMOVE, 6},
         {Op::POP, 13},
         {Op::ADD, 14},
         {Op::REMOVE, 14},
         {Op::ADD, 16},
         {Op::ADD, 4},
         {Op::ADD, 0},
         {Op::POP, 16},
         {Op::REMOVE, 0},
         {Op::REMOVE, 4},
         {Op::ADD, 15},
         {Op::ADD, 3},
         {Op::ADD, 10},
         {Op::REMOVE, 15},
         {Op::ADD, 3},
         {Op::POP, 3},
         {Op::ADD, 6},
         {Op::ADD, 3},
         {Op::ADD, 17},
         {Op::ADD, 2},
         {Op::ADD, 19},
         {Op::INTERSECT_RANGE, 125, 25},
         {Op::REMOVE, 10},
         {Op::ADD, 15},
         {Op::ADD, 7},
         {Op::REMOVE, 6},
         {Op::POP, 7},
         {Op::POP, 15},
         {Op::ADD, 14},
         {Op::ADD, 3},
         {Op::ADD, 10},
         {Op::ADD, 7},
         {Op::ADD, 6},
         {Op::REMOVE, 3},
         {Op::POP, 17},
         {Op::ADD, 11},
         {Op::ADD, 4},
         {Op::INTERSECT_RANGE, 88, 12},
         {Op::ADD, 15},
         {Op::ADD, 7},
         {Op::ADD, 13},
         {Op::INTERSECT_RANGE, 111, 43},
         {Op::ADD, 11},
         {Op::ADD, 11},
         {Op::ADD, 17},
         {Op::ADD, 0},
         {Op::ADD, 16},
         {Op::ADD, 16},
         {Op::INTERSECT_RANGE, 74, 29},
         {Op::INTERSECT_RANGE, 73, 10},
         {Op::ADD, 1},
         {Op::POP, 19},
         {Op::ADD, 4},
         {Op::REMOVE, 16},
         {Op::REMOVE, 6},
         {Op::ADD, 17},
         {Op::POP, 0},
         {Op::ADD, 10},
         {Op::ADD, 1},
         {Op::REMOVE, 4},
         {Op::ADD, 2},
         {Op::ADD, 0},
         {Op::ADD, 8},
         {Op::ADD, 7},
         {Op::ADD, 3}},
        {0, 1, 2, 3, 7, 8, 10, 11, 13, 14, 15, 17},
    },
    // Case 3.
    {
        {{Op::ADD, 43},
         {Op::INTERSECT_RANGE, 113, 34},
         {Op::ADD, 5},
         {Op::ADD, 30},
         {Op::POP, 43},
         {Op::INTERSECT_RANGE, 93, 6},
         {Op::ADD, 119},
         {Op::ADD, 39},
         {Op::ADD, 26},
         {Op::ADD, 64},
         {Op::REMOVE, 30},
         {Op::ADD, 2},
         {Op::INTERSECT_RANGE, 64, 1},
         {Op::ADD, 64},
         {Op::ADD, 24},
         {Op::ADD, 31},
         {Op::POP, 5},
         {Op::ADD, 104},
         {Op::REMOVE, 64},
         {Op::ADD, 106},
         {Op::POP, 39},
         {Op::INTERSECT_RANGE, 99, 88},
         {Op::ADD, 29},
         {Op::ADD, 106},
         {Op::POP, 106},
         {Op::REMOVE, 24},
         {Op::ADD, 44},
         {Op::INTERSECT_RANGE, 76, 1},
         {Op::ADD, 94},
         {Op::POP, 44},
         {Op::ADD, 7},
         {Op::ADD, 107},
         {Op::ADD, 64},
         {Op::REMOVE, 31},
         {Op::ADD, 88},
         {Op::ADD, 58},
         {Op::ADD, 34},
         {Op::ADD, 33},
         {Op::ADD, 42},
         {Op::INTERSECT_RANGE, 101, 31},
         {Op::ADD, 112},
         {Op::ADD, 45},
         {Op::ADD, 42},
         {Op::ADD, 60},
         {Op::ADD, 83},
         {Op::ADD, 64},
         {Op::REMOVE, 7},
         {Op::ADD, 11},
         {Op::ADD, 75},
         {Op::ADD, 2},
         {Op::ADD, 80},
         {Op::ADD, 74},
         {Op::INTERSECT_RANGE, 79, 76},
         {Op::ADD, 41},
         {Op::REMOVE, 42},
         {Op::ADD, 92},
         {Op::ADD, 18},
         {Op::ADD, 106},
         {Op::REMOVE, 75},
         {Op::REMOVE, 74},
         {Op::ADD, 116},
         {Op::ADD, 64},
         {Op::ADD, 104},
         {Op::REMOVE, 41},
         {Op::ADD, 5},
         {Op::ADD, 46},
         {Op::INTERSECT_RANGE, 108, 106},
         {Op::ADD, 6},
         {Op::ADD, 80},
         {Op::ADD, 31}},
        {64, 33, 2, 34, 58, 5, 6, 104, 11, 45, 46, 92, 80, 18, 26, 60, 29, 31},
    },
    // Case 4.
    {
        {{Op::ADD, 0},
         {Op::ADD, 2},
         {Op::REMOVE, 0},
         {Op::REMOVE, 2},
         {Op::ADD, 15},
         {Op::ADD, 2},
         {Op::REMOVE, 2},
         {Op::REMOVE, 15},
         {Op::ADD, 14},
         {Op::ADD, 12},
         {Op::ADD, 9},
         {Op::REMOVE, 14},
         {Op::ADD, 6},
         {Op::ADD, 4},
         {Op::ADD, 9},
         {Op::ADD, 4},
         {Op::ADD, 1},
         {Op::ADD, 3},
         {Op::REMOVE, 12},
         {Op::ADD, 16},
         {Op::ADD, 14},
         {Op::ADD, 3},
         {Op::INTERSECT_RANGE, 85, 39},
         {Op::INTERSECT_RANGE, 120, 2},
         {Op::ADD, 2},
         {Op::REMOVE, 16},
         {Op::INTERSECT_RANGE, 109, 26},
         {Op::POP, 1},
         {Op::POP, 2},
         {Op::ADD, 2},
         {Op::ADD, 16},
         {Op::ADD, 11},
         {Op::ADD, 16},
         {Op::ADD, 3},
         {Op::REMOVE, 6},
         {Op::ADD, 15},
         {Op::ADD, 5},
         {Op::ADD, 15},
         {Op::REMOVE, 14},
         {Op::ADD, 4},
         {Op::ADD, 12},
         {Op::ADD, 10},
         {Op::ADD, 10},
         {Op::REMOVE, 3},
         {Op::POP, 4},
         {Op::ADD, 0},
         {Op::POP, 5},
         {Op::ADD, 11},
         {Op::ADD, 12},
         {Op::INTERSECT_RANGE, 69, 46},
         {Op::POP, 9},
         {Op::REMOVE, 16},
         {Op::ADD, 3},
         {Op::ADD, 9},
         {Op::ADD, 4},
         {Op::ADD, 8},
         {Op::ADD, 10},
         {Op::ADD, 11},
         {Op::REMOVE, 10},
         {Op::POP, 11},
         {Op::REMOVE, 12},
         {Op::POP, 15},
         {Op::POP, 0},
         {Op::ADD, 2},
         {Op::ADD, 13},
         {Op::ADD, 4},
         {Op::ADD, 9},
         {Op::ADD, 17},
         {Op::ADD, 15},
         {Op::ADD, 9}},
        {2, 3, 4, 8, 9, 13, 15, 17},
    },
    // Case 5.
    {
        {{Op::ADD, 94},
         {Op::REMOVE, 94},
         {Op::ADD, 30},
         {Op::ADD, 71},
         {Op::REMOVE, 30},
         {Op::ADD, 20},
         {Op::ADD, 64},
         {Op::POP, 64},
         {Op::ADD, 28},
         {Op::ADD, 42},
         {Op::INTERSECT_RANGE, 117, 54},
         {Op::ADD, 24},
         {Op::ADD, 22},
         {Op::ADD, 11},
         {Op::ADD, 47},
         {Op::ADD, 72},
         {Op::ADD, 2},
         {Op::REMOVE, 42},
         {Op::ADD, 95},
         {Op::ADD, 48},
         {Op::ADD, 96},
         {Op::ADD, 35},
         {Op::ADD, 46},
         {Op::ADD, 64},
         {Op::ADD, 101},
         {Op::POP, 64},
         {Op::ADD, 34},
         {Op::POP, 2},
         {Op::ADD, 82},
         {Op::ADD, 39},
         {Op::REMOVE, 11},
         {Op::ADD, 54},
         {Op::REMOVE, 96},
         {Op::INTERSECT_RANGE, 122, 0},
         {Op::ADD, 119},
         {Op::POP, 35},
         {Op::REMOVE, 101},
         {Op::INTERSECT_RANGE, 91, 13},
         {Op::ADD, 19},
         {Op::ADD, 87},
         {Op::ADD, 105},
         {Op::REMOVE, 87},
         {Op::ADD, 99},
         {Op::ADD, 100},
         {Op::ADD, 72},
         {Op::POP, 100},
         {Op::ADD, 38},
         {Op::INTERSECT_RANGE, 92, 67},
         {Op::ADD, 89},
         {Op::REMOVE, 24},
         {Op::ADD, 67},
         {Op::POP, 38},
         {Op::ADD, 33},
         {Op::ADD, 76},
         {Op::ADD, 68},
         {Op::ADD, 58},
         {Op::ADD, 40},
         {Op::ADD, 113},
         {Op::ADD, 67},
         {Op::ADD, 31},
         {Op::ADD, 52},
         {Op::REMOVE, 46},
         {Op::ADD, 24},
         {Op::ADD, 86},
         {Op::ADD, 10},
         {Op::ADD, 85},
         {Op::ADD, 47},
         {Op::ADD, 4},
         {Op::REMOVE, 82},
         {Op::ADD, 87}},
        {4,  10, 19, 20, 22, 24, 28, 31, 33, 34, 39, 40, 47, 48,
         52, 54, 58, 67, 68, 71, 72, 76, 85, 86, 87, 89, 113},
    },
};

} // namespace

TEST(TranslateSASTests, test_python_int_set)
{
    for (const SetCase& set_case : SET_CASES) {
        PythonIntSet set;
        for (const Operation& operation : set_case.operations) {
            switch (operation.op) {
            case Op::ADD: set.add(operation.value); break;
            case Op::REMOVE: set.remove(operation.value); break;
            case Op::POP: ASSERT_EQ(set.pop(), operation.value); break;
            case Op::INTERSECT_RANGE: {
                PythonIntSet other = PythonIntSet::range(operation.value);
                other.remove(operation.removed);
                set.intersection_update(other);
                break;
            }
            }
        }
        ASSERT_EQ(set.elements(), set_case.elements);
        ASSERT_EQ(set.size(), set_case.elements.size());
    }
}

TEST(TranslateSASTests, test_sccs)
{
    // A graph with two cycles and one with a cycle through node 0.
    const std::vector<std::vector<int>> graph =
        {{1}, {2, 3}, {1}, {4}, {3, 5}, {}};
    const std::vector<std::vector<int>> expected = {{0}, {1, 2}, {3, 4}, {5}};
    ASSERT_EQ(get_sccs_adjacency_list(graph), expected);

    const std::vector<std::vector<int>> cycle = {{1}, {2}, {0, 3}, {}};
    const std::vector<std::vector<int>> expected_cycle = {{0, 1, 2}, {3}};
    ASSERT_EQ(get_sccs_adjacency_list(cycle), expected_cycle);
}

TEST(TranslateSASTests, test_translate_to_sas)
{
    pddl::Task task = pddl_parser::parse_task(
        pddl_parser::parse_nested_list(DOMAIN),
        pddl_parser::parse_nested_list(TASK));
    normalize(task, false);
    const InstantiatedTask instantiated_task = explore(task);
    const Options options;
    const FactGroups fact_groups =
        compute_groups(task, instantiated_task, options);
    const SASTask sas_task =
        translate_to_sas(task, instantiated_task, fact_groups, options);
    std::ostringstream out;
    std::ostringstream mutex_out;
    sas_task.output(out, mutex_out);
    EXPECT_EQ(out.str(), R"(begin_version
1
end_version
begin_metric
1
0
end_metric
8
begin_variable
var0
-1
4
Atom at(l1)
Atom at(l2)
Atom at(l3)
<none of those>
end_variable
begin_variable
var1
-1
2
Atom broken()
NegatedAtom broken()
end_variable
begin_variable
var2
0
2
Atom ok(l1)
NegatedAtom ok(l1)
end_variable
begin_variable
var3
-1
2
Atom ok(l2)
NegatedAtom ok(l2)
end_variable
begin_variable
var4
0
2
Atom ok(l3)
NegatedAtom ok(l3)
end_variable
begin_variable
var5
-1
2
Atom visited(l1)
NegatedAtom visited(l1)
end_variable
begin_variable
var6
-1
2
Atom visited(l2)
NegatedAtom visited(l2)
end_variable
begin_variable
var7
-1
2
Atom visited(l3)
NegatedAtom visited(l3)
end_variable
begin_state
0
1
1
0
0
0
1
1
end_state
begin_goal
3
0 2
1 1
2 0
end_goal
6
begin_operator
move l1 l2
2
0 0
1 1
2
3/4
2
0 0 1
0 6 0
1/4
2
0 1 0
0 5 1
0
end_operator
begin_operator
move l2 l3
2
0 1
1 1
2
3/4
2
0 0 2
0 7 0
1/4
1
0 1 0
0
end_operator
begin_operator
move l3 l1
2
0 2
1 1
2
3/4
2
0 0 0
0 5 0
1/4
2
0 1 0
0 7 1
0
end_operator
begin_operator
repair l1
3
0 0
1 0
2 1
1
1
1
0 1 1
2
end_operator
begin_operator
repair l2
3
0 1
1 0
3 1
1
1
1
0 1 1
2
end_operator
begin_operator
repair l3
3
0 2
1 0
4 1
1
1
1
0 1 1
2
end_operator
3
begin_rule
1
5 0
2 1 0
end_rule
begin_rule
1
5 1
2 0 1
end_rule
begin_rule
1
7 1
4 0 1
end_rule
8
)");
}

TEST(TranslateSASTests, test_simplify_and_order_variables)
{
    pddl::Task task = pddl_parser::parse_task(
        pddl_parser::parse_nested_list(DOMAIN),
        pddl_parser::parse_nested_list(TASK));
    normalize(task, false);
    const InstantiatedTask instantiated_task = explore(task);
    const Options options;
    const FactGroups fact_groups =
        compute_groups(task, instantiated_task, options);
    SASTask sas_task =
        translate_to_sas(task, instantiated_task, fact_groups, options);
    ASSERT_EQ(
        filter_unreachable_propositions(sas_task, false),
        SimplificationResult::SIMPLIFIED);
    find_and_apply_variable_order(sas_task, true, true, false);
    std::ostringstream out;
    std::ostringstream mutex_out;
    sas_task.output(out, mutex_out);
    EXPECT_EQ(out.str(), R"(begin_version
1
end_version
begin_metric
1
0
end_metric
6
begin_variable
var0
0
2
Atom ok(l3)
NegatedAtom ok(l3)
end_variable
begin_variable
var1
-1
2
Atom visited(l1)
NegatedAtom visited(l1)
end_variable
begin_variable
var2
-1
2
Atom visited(l3)
NegatedAtom visited(l3)
end_variable
begin_variable
var3
0
2
Atom ok(l1)
NegatedAtom ok(l1)
end_variable
begin_variable
var4
-1
3
Atom at(l1)
Atom at(l2)
Atom at(l3)
end_variable
begin_variable
var5
-1
2
Atom broken()
NegatedAtom broken()
end_variable
begin_state
0
0
1
1
0
1
end_state
begin_goal
3
3 0
4 2
5 1
end_goal
5
begin_operator
move l1 l2
2
4 0
5 1
2
3/4
1
0 4 1
1/4
2
0 5 0
0 1 1
0
end_operator
begin_operator
move l2 l3
2
4 1
5 1
2
3/4
2
0 4 2
0 2 0
1/4
1
0 5 0
0
end_operator
begin_operator
move l3 l1
2
4 2
5 1
2
3/4
2
0 4 0
0 1 0
1/4
2
0 5 0
0 2 1
0
end_operator
begin_operator
repair l1
3
4 0
5 0
3 1
1
1
1
0 5 1
2
end_operator
begin_operator
repair l3
3
4 2
5 0
0 1
1
1
1
0 5 1
2
end_operator
3
begin_rule
1
1 0
3 1 0
end_rule
begin_rule
1
1 1
3 0 1
end_rule
begin_rule
1
2 1
0 0 1
end_rule
0
)");
    EXPECT_EQ(mutex_out.str(), "");
}

TEST(TranslateSASTests, test_budget_compilation)
{
    SASTask sas_task = make_compilation_task();
    augment_task_by_budget(sas_task, 3, BudgetCostType::COST);

    EXPECT_EQ(sas_task.variables.ranges, (std::vector<int>{4, 2, 2}));
    EXPECT_EQ(sas_task.variables.axiom_layers, (std::vector<int>{-1, -1, 0}));
    EXPECT_EQ(
        sas_task.variables.value_names[0],
        (std::vector<std::string>{"Atom budget(0)",
                                  "Atom budget(1)",
                                  "Atom budget(2)",
                                  "Atom budget(3)"}));
    EXPECT_EQ(sas_task.init.values, (std::vector<int>{3, 1, 0}));
    EXPECT_EQ(sas_task.goal.pairs, (std::vector<VarValPair>{{1, 0}}));
    ASSERT_EQ(sas_task.mutexes.size(), 1);
    EXPECT_EQ(
        sas_task.mutexes[0].facts,
        (std::vector<VarValPair>{{1, 0}, {1, 1}}));

    ASSERT_EQ(sas_task.operators.size(), 3);
    expect_operator(
        sas_task.operators[0],
        "(a budget2 budget0)",
        {{0, 2}, {1, 1}},
        {{Rational(1, 2), {{{0, 0}, {}}, {{1, 0}, {}}}},
         {Rational(1, 2), {{{0, 0}, {}}, {{1, 0}, {{2, 0}}}}}},
        2);
    expect_operator(
        sas_task.operators[1],
        "(a budget3 budget1)",
        {{0, 3}, {1, 1}},
        {{Rational(1, 2), {{{0, 1}, {}}, {{1, 0}, {}}}},
         {Rational(1, 2), {{{0, 1}, {}}, {{1, 0}, {{2, 0}}}}}},
        2);
    expect_operator(sas_task.operators[2], "(b)", {}, {{1, {{{1, 1}, {}}}}}, 0);

    ASSERT_EQ(sas_task.axioms.size(), 1);
    EXPECT_EQ(sas_task.axioms[0].condition, (std::vector<VarValPair>{{1, 0}}));
    EXPECT_EQ(sas_task.axioms[0].effect, (VarValPair{2, 1}));
}

TEST(TranslateSASTests, test_budget_compilation_cost_types)
{
    // The cost of (a) exceeds the budget.
    SASTask sas_task = make_compilation_task();
    augment_task_by_budget(sas_task, 1, BudgetCostType::COST);
    ASSERT_EQ(sas_task.operators.size(), 1);
    EXPECT_EQ(sas_task.operators[0].name, "(b)");

    sas_task = make_compilation_task();
    augment_task_by_budget(sas_task, 1, BudgetCostType::ONE);
    ASSERT_EQ(sas_task.operators.size(), 2);
    EXPECT_EQ(sas_task.operators[0].name, "(a budget1 budget0)");
    EXPECT_EQ(sas_task.operators[0].cost, 2);
    expect_operator(
        sas_task.operators[1],
        "(b budget1 budget0)",
        {{0, 1}},
        {{1, {{{0, 0}, {}}, {{1, 1}, {}}}}},
        0);

    sas_task = make_compilation_task();
    augment_task_by_budget(sas_task, 3, BudgetCostType::PLUS_ONE);
    ASSERT_EQ(sas_task.operators.size(), 4);
    EXPECT_EQ(sas_task.operators[0].name, "(a budget3 budget0)");
    EXPECT_EQ(sas_task.operators[1].name, "(b budget1 budget0)");
    EXPECT_EQ(sas_task.operators[3].name, "(b budget3 budget2)");

    sas_task = make_compilation_task();
    augment_task_by_budget(sas_task, 2, BudgetCostType::MIN_ONE);
    ASSERT_EQ(sas_task.operators.size(), 3);
    EXPECT_EQ(sas_task.operators[0].name, "(a budget2 budget0)");
    EXPECT_EQ(sas_task.operators[1].name, "(b budget1 budget0)");
    EXPECT_EQ(sas_task.operators[2].name, "(b budget2 budget1)");

    sas_task = make_compilation_task(Rational(3, 2));
    EXPECT_THROW(
        augment_task_by_budget(sas_task, 3, BudgetCostType::COST),
        TranslateError);
}

TEST(TranslateSASTests, test_discount_compilation)
{
    SASTask sas_task = make_compilation_task();
    augment_task_by_discount_factor(sas_task, Rational(1, 4));

    ASSERT_EQ(sas_task.operators.size(), 2);
    expect_operator(
        sas_task.operators[0],
        "(a)",
        {{0, 1}},
        {{Rational(1, 8), {{{0, 0}, {}}}},
         {Rational(1, 8), {{{0, 0}, {{1, 0}}}}},
         {Rational(3, 4), {{{0, 0}, {}}}}},
        2);
    expect_operator(
        sas_task.operators[1],
        "(b)",
        {},
        {{Rational(1, 4), {{{0, 1}, {}}}}, {Rational(3, 4), {{{0, 0}, {}}}}},
        0);
}

TEST(TranslateSASTests, test_filter_unimportant_operators)
{
    for (const bool filter_unimportant_ops : {true, false}) {
        std::vector<SASOperator> operators;
        operators.emplace_back(
            "(a)",
            std::vector<VarValPair>{{0, 1}},
            std::vector<SASOutcome>{SASOutcome(1, {{{0, 0}, {}}})},
            1);
        operators.emplace_back(
            "(b)",
            std::vector<VarValPair>{},
            std::vector<SASOutcome>{SASOutcome(Rational(1, 2), {{{1, 0}, {}}}),
                                    SASOutcome(Rational(1, 2), {{{0, 0}, {}}})},
            1);
        operators.emplace_back(
            "(c)",
            std::vector<VarValPair>{{1, 1}},
            std::vector<SASOutcome>{SASOutcome(1, {{{1, 0}, {}}})},
            1);
        SASTask sas_task(
            SASVariables{.ranges = {2, 2},
                         .axiom_layers = {-1, -1},
                         .value_names = {{"Atom p()", "NegatedAtom p()"},
                                         {"Atom q()", "NegatedAtom q()"}}},
            {},
            SASInit{.values = {1, 1}},
            SASGoal({{0, 0}}),
            std::nullopt,
            std::move(operators),
            {},
            pddl::Metric::MINIMIZE,
            false);

        // Variable 1 is unimportant, so (c) has no effects left.
        find_and_apply_variable_order(
            sas_task,
            false,
            true,
            filter_unimportant_ops);

        ASSERT_EQ(sas_task.operators.size(), filter_unimportant_ops ? 2 : 3);
        expect_operator(
            sas_task.operators[0],
            "(a)",
            {{0, 1}},
            {{1, {{{0, 0}, {}}}}},
            1);
        expect_operator(
            sas_task.operators[1],
            "(b)",
            {},
            {{Rational(1, 2), {}}, {Rational(1, 2), {{{0, 0}, {}}}}},
            1);
        if (!filter_unimportant_ops) {
            expect_operator(sas_task.operators[2], "(c)", {}, {{1, {}}}, 1);
        }
    }
}
