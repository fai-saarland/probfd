#include <gtest/gtest.h>

#include "translate/common/errors.h"
#include "translate/common/sccs.h"
#include "translate/fact_groups.h"
#include "translate/instantiation/instantiate.h"
#include "translate/normalize.h"
#include "translate/options.h"
#include "translate/sas_tasks.h"
#include "translate/simplify.h"
#include "translate/translation/translate_to_sas.h"
#include "translate/variable_order.h"

#include "translate/compilations/budget.h"
#include "translate/compilations/discount.h"
#include "translate/compilations/goal_effects.h"

#include "translate/parser/lisp_parser.h"
#include "translate/parser/parsing_functions.h"

#include "translate/pddl/tasks.h"

#include <sstream>
#include <string>
#include <string_view>
#include <vector>

/*
  The expected values are the reference output of the translator for the
  same files, except where the tests say otherwise.
*/

using namespace translate;

namespace {

/*
  A task with a variable v0, a derived variable v1 and the operators
  (a) with cost 2 and two outcomes, one with a conditional effect, and (b)
  with cost 0.
*/
SASTask make_compilation_task(common::Rational cost_of_a = 2)
{
    std::vector<SASOperator> operators;
    operators.emplace_back(
        "(b)",
        std::vector<FactPair>{},
        std::vector<SASOutcome>{
            SASOutcome(1, {{.fact = {.var = 0, .value = 1}, .condition = {}}})},
        0);
    operators.emplace_back(
        "(a)",
        std::vector<FactPair>{{.var = 0, .value = 1}},
        std::vector<SASOutcome>{
            SASOutcome(
                common::Rational(1, 2),
                {{.fact = {.var = 0, .value = 0}, .condition = {}}}),
            SASOutcome(
                common::Rational(1, 2),
                {{.fact = {.var = 0, .value = 0},
                  .condition = {{.var = 1, .value = 0}}}})},
        cost_of_a);
    std::vector<SASAxiom> axioms;
    axioms.emplace_back(
        std::vector<FactPair>{{.var = 0, .value = 0}},
        FactPair{.var = 1, .value = 1});
    return SASTask(
        SASVariables{.ranges = {2, 2},
                     .axiom_layers = {-1, 0},
                     .value_names = {{"Atom p()", "NegatedAtom p()"},
                                     {"Atom q()", "NegatedAtom q()"}}},
        {SASMutexGroup({{.var = 0, .value = 0}, {.var = 0, .value = 1}})},
        SASInit{.values = {1, 0}},
        SASGoal({{.var = 0, .value = 0}}),
        std::nullopt,
        std::move(operators),
        std::move(axioms),
        pddl::Metric::MINIMIZE,
        false);
}

struct ExpectedOutcome {
    common::Rational probability;
    std::vector<SASEffect> cond_eff;
};

void expect_operator(
    const SASOperator& op,
    std::string_view name,
    const std::vector<FactPair>& precondition,
    const std::vector<ExpectedOutcome>& outcomes,
    common::Rational cost)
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

} // namespace

TEST(TranslateSASTests, test_sccs)
{
    // A graph with two cycles and one with a cycle through node 0.
    const std::vector<std::vector<int>> graph =
        {{1}, {2, 3}, {1}, {4}, {3, 5}, {}};
    const std::vector<std::vector<int>> expected = {{0}, {1, 2}, {3, 4}, {5}};
    ASSERT_EQ(common::get_sccs_adjacency_list(graph), expected);

    const std::vector<std::vector<int>> cycle = {{1}, {2}, {0, 3}, {}};
    const std::vector<std::vector<int>> expected_cycle = {{0, 1, 2}, {3}};
    ASSERT_EQ(common::get_sccs_adjacency_list(cycle), expected_cycle);
}

TEST(TranslateSASTests, test_translate_to_sas)
{
    pddl::Task task = parser::parse_task(
        parser::parse_nested_list(DOMAIN),
        parser::parse_nested_list(TASK));
    normalize(task, false);
    const instantiation::InstantiatedTask instantiated_task =
        instantiation::explore(task);
    const Options options;
    const FactGroups fact_groups =
        compute_groups(task, instantiated_task, options);
    const SASTask sas_task = translation::translate_to_sas(
        task,
        instantiated_task,
        fact_groups,
        options);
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
    pddl::Task task = parser::parse_task(
        parser::parse_nested_list(DOMAIN),
        parser::parse_nested_list(TASK));
    normalize(task, false);
    const instantiation::InstantiatedTask instantiated_task =
        instantiation::explore(task);
    const Options options;
    const FactGroups fact_groups =
        compute_groups(task, instantiated_task, options);
    SASTask sas_task = translation::translate_to_sas(
        task,
        instantiated_task,
        fact_groups,
        options);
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
0 1 1
0 5 0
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
0 2 0
0 4 2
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
0 1 0
0 4 0
1/4
2
0 2 1
0 5 0
0
end_operator
begin_operator
repair l1
3
3 1
4 0
5 0
1
1
1
0 5 1
2
end_operator
begin_operator
repair l3
3
0 1
4 2
5 0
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
    compilations::augment_task_by_budget(sas_task, 3, BudgetCostType::COST);

    EXPECT_EQ(sas_task.variables.ranges, (std::vector<int>{4, 2, 2}));
    EXPECT_EQ(sas_task.variables.axiom_layers, (std::vector<int>{-1, -1, 0}));
    EXPECT_EQ(
        sas_task.variables.value_names[0],
        (std::vector<std::string>{"Atom budget(0)",
                                  "Atom budget(1)",
                                  "Atom budget(2)",
                                  "Atom budget(3)"}));
    EXPECT_EQ(sas_task.init.values, (std::vector<int>{3, 1, 0}));
    EXPECT_EQ(
        sas_task.goal.pairs,
        (std::vector<FactPair>{{.var = 1, .value = 0}}));
    ASSERT_EQ(sas_task.mutexes.size(), 1);
    EXPECT_EQ(
        sas_task.mutexes[0].facts,
        (std::vector<FactPair>{{.var = 1, .value = 0},
                               {.var = 1, .value = 1}}));

    ASSERT_EQ(sas_task.operators.size(), 3);
    expect_operator(
        sas_task.operators[0],
        "(a budget2 budget0)",
        {{.var = 0, .value = 2}, {.var = 1, .value = 1}},
        {{.probability = common::Rational(1, 2),
          .cond_eff = {{.fact = {.var = 0, .value = 0}, .condition = {}},
                       {.fact = {.var = 1, .value = 0}, .condition = {}}}},
         {.probability = common::Rational(1, 2),
          .cond_eff = {{.fact = {.var = 0, .value = 0}, .condition = {}},
                       {.fact = {.var = 1, .value = 0},
                        .condition = {{.var = 2, .value = 0}}}}}},
        2);
    expect_operator(
        sas_task.operators[1],
        "(a budget3 budget1)",
        {{.var = 0, .value = 3}, {.var = 1, .value = 1}},
        {{.probability = common::Rational(1, 2),
          .cond_eff = {{.fact = {.var = 0, .value = 1}, .condition = {}},
                       {.fact = {.var = 1, .value = 0}, .condition = {}}}},
         {.probability = common::Rational(1, 2),
          .cond_eff = {{.fact = {.var = 0, .value = 1}, .condition = {}},
                       {.fact = {.var = 1, .value = 0},
                        .condition = {{.var = 2, .value = 0}}}}}},
        2);
    expect_operator(
        sas_task.operators[2],
        "(b)",
        {},
        {{.probability = 1,
          .cond_eff = {{.fact = {.var = 1, .value = 1}, .condition = {}}}}},
        0);

    ASSERT_EQ(sas_task.axioms.size(), 1);
    EXPECT_EQ(
        sas_task.axioms[0].condition,
        (std::vector<FactPair>{{.var = 1, .value = 0}}));
    EXPECT_EQ(sas_task.axioms[0].effect, (FactPair{.var = 2, .value = 1}));
}

TEST(TranslateSASTests, test_budget_compilation_cost_types)
{
    // The cost of (a) exceeds the budget.
    SASTask sas_task = make_compilation_task();
    compilations::augment_task_by_budget(sas_task, 1, BudgetCostType::COST);
    ASSERT_EQ(sas_task.operators.size(), 1);
    EXPECT_EQ(sas_task.operators[0].name, "(b)");

    sas_task = make_compilation_task();
    compilations::augment_task_by_budget(sas_task, 1, BudgetCostType::ONE);
    ASSERT_EQ(sas_task.operators.size(), 2);
    EXPECT_EQ(sas_task.operators[0].name, "(a budget1 budget0)");
    EXPECT_EQ(sas_task.operators[0].cost, 2);
    expect_operator(
        sas_task.operators[1],
        "(b budget1 budget0)",
        {{.var = 0, .value = 1}},
        {{.probability = 1,
          .cond_eff = {{.fact = {.var = 0, .value = 0}, .condition = {}},
                       {.fact = {.var = 1, .value = 1}, .condition = {}}}}},
        0);

    sas_task = make_compilation_task();
    compilations::augment_task_by_budget(sas_task, 3, BudgetCostType::PLUS_ONE);
    ASSERT_EQ(sas_task.operators.size(), 4);
    EXPECT_EQ(sas_task.operators[0].name, "(a budget3 budget0)");
    EXPECT_EQ(sas_task.operators[1].name, "(b budget1 budget0)");
    EXPECT_EQ(sas_task.operators[3].name, "(b budget3 budget2)");

    sas_task = make_compilation_task();
    compilations::augment_task_by_budget(sas_task, 2, BudgetCostType::MIN_ONE);
    ASSERT_EQ(sas_task.operators.size(), 3);
    EXPECT_EQ(sas_task.operators[0].name, "(a budget2 budget0)");
    EXPECT_EQ(sas_task.operators[1].name, "(b budget1 budget0)");
    EXPECT_EQ(sas_task.operators[2].name, "(b budget2 budget1)");

    sas_task = make_compilation_task(common::Rational(3, 2));
    EXPECT_THROW(
        compilations::augment_task_by_budget(sas_task, 3, BudgetCostType::COST),
        common::IncompatibleOptionsError);
}

TEST(TranslateSASTests, test_discount_compilation)
{
    SASTask sas_task = make_compilation_task();
    compilations::augment_task_by_discount_factor(
        sas_task,
        common::Rational(1, 4),
        {{.fact = {.var = 0, .value = 0}, .condition = {}}});

    ASSERT_EQ(sas_task.operators.size(), 2);
    expect_operator(
        sas_task.operators[0],
        "(a)",
        {{.var = 0, .value = 1}},
        {{.probability = common::Rational(1, 8),
          .cond_eff = {{.fact = {.var = 0, .value = 0}, .condition = {}}}},
         {.probability = common::Rational(1, 8),
          .cond_eff = {{.fact = {.var = 0, .value = 0},
                        .condition = {{.var = 1, .value = 0}}}}},
         {.probability = common::Rational(3, 4),
          .cond_eff = {{.fact = {.var = 0, .value = 0}, .condition = {}}}}},
        2);
    expect_operator(
        sas_task.operators[1],
        "(b)",
        {},
        {{.probability = common::Rational(1, 4),
          .cond_eff = {{.fact = {.var = 0, .value = 1}, .condition = {}}}},
         {.probability = common::Rational(3, 4),
          .cond_eff = {{.fact = {.var = 0, .value = 0}, .condition = {}}}}},
        0);
}

TEST(TranslateSASTests, test_goal_effects)
{
    SASTask sas_task = make_compilation_task();
    EXPECT_EQ(
        compilations::make_goal_effects(sas_task),
        (std::vector<SASEffect>{
            {.fact = {.var = 0, .value = 0}, .condition = {}}}));
    EXPECT_EQ(sas_task.variables.ranges.size(), 2);
    EXPECT_EQ(sas_task.axioms.size(), 1);
    EXPECT_EQ(
        sas_task.goal.pairs,
        (std::vector<FactPair>{{.var = 0, .value = 0}}));

    sas_task.goal = SASGoal({{.var = 0, .value = 0}, {.var = 1, .value = 1}});
    EXPECT_EQ(
        compilations::make_goal_effects(sas_task),
        (std::vector<SASEffect>{
            {.fact = {.var = 2, .value = 0}, .condition = {}}}));
    EXPECT_EQ(sas_task.variables.ranges, (std::vector<int>{2, 2, 2, 2}));
    EXPECT_EQ(
        sas_task.variables.axiom_layers,
        (std::vector<int>{-1, 0, -1, 1}));
    EXPECT_EQ(
        sas_task.variables.value_names[2],
        (std::vector<std::string>{"Atom given-up()",
                                  "NegatedAtom given-up()"}));
    EXPECT_EQ(
        sas_task.variables.value_names[3],
        (std::vector<std::string>{"Atom goal-reached()",
                                  "NegatedAtom goal-reached()"}));
    EXPECT_EQ(sas_task.init.values, (std::vector<int>{1, 0, 1, 1}));
    EXPECT_EQ(
        sas_task.goal.pairs,
        (std::vector<FactPair>{{.var = 3, .value = 0}}));
    ASSERT_EQ(sas_task.axioms.size(), 3);
    EXPECT_EQ(
        sas_task.axioms[1].condition,
        (std::vector<FactPair>{{.var = 0, .value = 0},
                               {.var = 1, .value = 1}}));
    EXPECT_EQ(sas_task.axioms[1].effect, (FactPair{.var = 3, .value = 0}));
    EXPECT_EQ(
        sas_task.axioms[2].condition,
        (std::vector<FactPair>{{.var = 2, .value = 0}}));
    EXPECT_EQ(sas_task.axioms[2].effect, (FactPair{.var = 3, .value = 0}));
}

TEST(TranslateSASTests, test_filter_unimportant_operators)
{
    for (const bool filter_unimportant_ops : {true, false}) {
        std::vector<SASOperator> operators;
        operators.emplace_back(
            "(a)",
            std::vector<FactPair>{{.var = 0, .value = 1}},
            std::vector<SASOutcome>{SASOutcome(
                1,
                {{.fact = {.var = 0, .value = 0}, .condition = {}}})},
            1);
        operators.emplace_back(
            "(b)",
            std::vector<FactPair>{},
            std::vector<SASOutcome>{
                SASOutcome(
                    common::Rational(1, 2),
                    {{.fact = {.var = 1, .value = 0}, .condition = {}}}),
                SASOutcome(
                    common::Rational(1, 2),
                    {{.fact = {.var = 0, .value = 0}, .condition = {}}})},
            1);
        operators.emplace_back(
            "(c)",
            std::vector<FactPair>{{.var = 1, .value = 1}},
            std::vector<SASOutcome>{SASOutcome(
                1,
                {{.fact = {.var = 1, .value = 0}, .condition = {}}})},
            1);
        SASTask sas_task(
            SASVariables{.ranges = {2, 2},
                         .axiom_layers = {-1, -1},
                         .value_names = {{"Atom p()", "NegatedAtom p()"},
                                         {"Atom q()", "NegatedAtom q()"}}},
            {},
            SASInit{.values = {1, 1}},
            SASGoal({{.var = 0, .value = 0}}),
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
            {{.var = 0, .value = 1}},
            {{.probability = 1,
              .cond_eff = {{.fact = {.var = 0, .value = 0}, .condition = {}}}}},
            1);
        expect_operator(
            sas_task.operators[1],
            "(b)",
            {},
            {{.probability = common::Rational(1, 2), .cond_eff = {}},
             {.probability = common::Rational(1, 2),
              .cond_eff = {{.fact = {.var = 0, .value = 0}, .condition = {}}}}},
            1);
        if (!filter_unimportant_ops) {
            expect_operator(
                sas_task.operators[2],
                "(c)",
                {},
                {{.probability = 1, .cond_eff = {}}},
                1);
        }
    }
}
