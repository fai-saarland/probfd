#include <gtest/gtest.h>

#include "probfd/merge_and_shrink/distances.h"
#include "probfd/merge_and_shrink/factored_mapping.h"
#include "probfd/merge_and_shrink/factored_transition_system.h"
#include "probfd/merge_and_shrink/fts_factory.h"
#include "probfd/merge_and_shrink/transition_system.h"

#include "probfd/merge_and_shrink/shrink_strategies/shrink_strategy_bisimulation.h"

#include "probfd/merge_and_shrink/prune_strategies/prune_strategy_reachable.h"
#include "probfd/merge_and_shrink/prune_strategies/prune_strategy_sequential.h"
#include "probfd/merge_and_shrink/prune_strategies/prune_strategy_solvable.h"

#include "probfd/merge_and_shrink/label_reductions/label_reduction.h"

#include "probfd/json/json.h"

#include "probfd/task_termination_cost_function.h"

#include "downward/utils/logging.h"
#include "downward/utils/rng.h"

#include "tests/tasks/blocksworld.h"
#include "tests/test_resources.h"

#include <format>
#include <fstream>
#include <numeric>
#include <sstream>
#include <utility>

using namespace downward;
using namespace probfd;
using namespace probfd::merge_and_shrink;
using namespace probfd::merge_and_shrink::label_reductions;
using namespace probfd::merge_and_shrink::prune_strategies;
using namespace probfd::merge_and_shrink::shrink_strategies;

using namespace tests;

namespace {
// The termination costs of a planning task with the default termination costs.
const TerminationCostPair DEFAULT_TERMINATION_COSTS{
    .non_goal_termination_cost = INFINITE_VALUE,
    .goal_termination_cost = 0_vt};
} // namespace

TEST(MnSTests, test_atomic_fts)
{
    BlocksWorldFactIndex fact_index(1);
    BlocksWorldOperatorIndex operator_index(fact_index);

    auto task = create_probabilistic_blocksworld_task(
        fact_index,
        operator_index,
        {{0}},
        {{0}});

    const auto& variables = get_shared_variables(task);

    utils::LogProxy log(std::make_shared<utils::Log>(utils::Verbosity::SILENT));
    FactoredTransitionSystem fts =
        create_factored_transition_system(to_refs(task), log);

    ASSERT_EQ(fts.get_size(), variables->get_num_variables())
        << "Unexpected number of atomic factors!";

    for (int i = 0; std::cmp_not_equal(i, fts.get_size()); ++i) {
        const auto& ts = fts.get_transition_system(i);
        std::ifstream file(
            get_test_resource(std::format("mns_tests/bw1_ts_{}.json", i)));
        const auto expected_ts = json::read<TransitionSystem>(file);
        ASSERT_EQ(ts, expected_ts) << std::format(
            "Transition system {} did not match the expected transition "
            "system!",
            i);
    }
}

TEST(MnSTests, test_atomic_fts2)
{
    BlocksWorldFactIndex fact_index(2);
    BlocksWorldOperatorIndex operator_index(fact_index);

    auto task = create_probabilistic_blocksworld_task(
        fact_index,
        operator_index,
        {{0, 1}},
        {{0, 1}});

    const auto& variables = get_shared_variables(task);

    utils::LogProxy log(std::make_shared<utils::Log>(utils::Verbosity::SILENT));
    FactoredTransitionSystem fts =
        create_factored_transition_system(to_refs(task), log);

    ASSERT_EQ(fts.get_size(), variables->get_num_variables())
        << "Unexpected number of atomic factors!";

    for (int i = 0; std::cmp_not_equal(i, fts.get_size()); ++i) {
        const auto& ts = fts.get_transition_system(i);
        std::ifstream file(
            get_test_resource(std::format("mns_tests/bw2_ts_{}.json", i)));
        const auto expected_ts = json::read<TransitionSystem>(file);
        ASSERT_EQ(ts, expected_ts) << std::format(
            "Transition system {} did not match the expected transition "
            "system!",
            i);
    }
}

TEST(MnSTests, test_atomic_fts3)
{
    BlocksWorldFactIndex fact_index(3);
    BlocksWorldOperatorIndex operator_index(fact_index);

    auto task = create_probabilistic_blocksworld_task(
        fact_index,
        operator_index,
        {{0, 1, 2}},
        {{0, 1, 2}});

    const auto& variables = get_shared_variables(task);

    utils::LogProxy log(std::make_shared<utils::Log>(utils::Verbosity::SILENT));
    FactoredTransitionSystem fts =
        create_factored_transition_system(to_refs(task), log);

    ASSERT_EQ(fts.get_size(), variables->get_num_variables())
        << "Unexpected number of atomic factors!";

    for (int i = 0; std::cmp_not_equal(i, fts.get_size()); ++i) {
        const auto& ts = fts.get_transition_system(i);
        std::ifstream file(
            get_test_resource(std::format("mns_tests/bw3_ts_{}.json", i)));
        const auto expected_ts = json::read<TransitionSystem>(file);
        ASSERT_EQ(ts, expected_ts) << std::format(
            "Transition system {} did not match the expected transition "
            "system!",
            i);
    }
}

TEST(MnSTests, test_merge1)
{
    utils::LogProxy log(std::make_shared<utils::Log>(utils::Verbosity::SILENT));

    std::ifstream labels_file(get_test_resource("mns_tests/bw3_labels.json"));
    std::ifstream file1(get_test_resource("mns_tests/bw3_ts_0.json"));
    std::ifstream file2(get_test_resource("mns_tests/bw3_ts_1.json"));

    auto labels = json::read<Labels>(labels_file);
    auto ts1 = json::read<TransitionSystem>(file1);
    auto ts2 = json::read<TransitionSystem>(file2);

    auto ts = TransitionSystem::merge(labels, ts1, ts2, log);

    std::ifstream e_file(get_test_resource("mns_tests/bw3_ts_01.json"));
    auto expected_ts = json::read<TransitionSystem>(e_file);

    ASSERT_EQ(*ts, expected_ts) << "Transition system did not match expected "
                                   "transition system!";
}

TEST(MnSTests, test_merge2)
{
    BlocksWorldFactIndex fact_index(3);
    BlocksWorldOperatorIndex operator_index(fact_index);

    auto task = create_probabilistic_blocksworld_task(
        fact_index,
        operator_index,
        {{0, 1, 2}},
        {{0, 1, 2}});

    const auto& variables = get_shared_variables(task);

    utils::LogProxy log(std::make_shared<utils::Log>(utils::Verbosity::SILENT));
    FactoredTransitionSystem fts =
        create_factored_transition_system(to_refs(task), log);

    ASSERT_EQ(fts.get_size(), variables->get_num_variables())
        << "Unexpected number of atomic factors!";

    auto ts56 = TransitionSystem::merge(
        fts.get_labels(),
        fts.get_transition_system(5),
        fts.get_transition_system(6),
        log);

    auto ts456 = TransitionSystem::merge(
        fts.get_labels(),
        fts.get_transition_system(4),
        *ts56,
        log);

    auto ts3456 = TransitionSystem::merge(
        fts.get_labels(),
        fts.get_transition_system(3),
        *ts456,
        log);

    auto ts23456 = TransitionSystem::merge(
        fts.get_labels(),
        fts.get_transition_system(2),
        *ts3456,
        log);

    auto ts123456 = TransitionSystem::merge(
        fts.get_labels(),
        fts.get_transition_system(1),
        *ts23456,
        log);

    auto ts = TransitionSystem::merge(
        fts.get_labels(),
        fts.get_transition_system(0),
        *ts123456,
        log);

    std::ifstream e_file(get_test_resource("mns_tests/bw3_ts_0123456.json"));
    auto expected_ts = json::read<TransitionSystem>(e_file);

    ASSERT_EQ(*ts, expected_ts) << "Transition system did not match expected "
                                   "transition system!";
}

TEST(MnSTests, test_shrink_all)
{
    utils::LogProxy log(std::make_shared<utils::Log>(utils::Verbosity::SILENT));

    std::ifstream labels_file(get_test_resource("mns_tests/bw3_labels.json"));
    std::ifstream ts_file(get_test_resource("mns_tests/bw3_ts_0.json"));

    const auto labels = json::read<Labels>(labels_file);
    auto ts = json::read<TransitionSystem>(ts_file);

    StateEquivalenceRelation eq_rel{
        std::views::iota(0uz, ts.get_size()) |
                                    std::ranges::to<std::forward_list<int>>()};
    std::vector state_mapping(ts.get_size(), 0);
    ts.apply_abstraction(labels, eq_rel, state_mapping, log);

    std::ifstream e_file(
        get_test_resource("mns_tests/bw3_ts_0_shrink_all.json"));
    auto expected_ts = json::read<TransitionSystem>(e_file);

    ASSERT_EQ(ts, expected_ts) << "Transition system did not match expected "
                                  "transition system!";
}

TEST(MnSTests, test_projection_distances)
{
    utils::LogProxy log(std::make_shared<utils::Log>(utils::Verbosity::SILENT));

    std::ifstream labels_file(get_test_resource("mns_tests/bw3_labels.json"));
    const auto labels = json::read<Labels>(labels_file);

    for (int i = 0; i != 5; ++i) {
        std::ifstream file(
            get_test_resource(std::format("mns_tests/bw3_ts_{}.json", i)));
        auto ts = json::read<TransitionSystem>(file);

        std::ifstream d_file(get_test_resource(
            std::format("mns_tests/bw3_ts_{}_distances.json", i)));
        auto value_table = json::read<std::vector<value_t>>(d_file);

        std::vector distances(ts.get_size(), -INFINITE_VALUE);
        compute_goal_distances(
            labels,
            DEFAULT_TERMINATION_COSTS,
            ts,
            distances);

        for (size_t k = 0; k != value_table.size(); ++k) {
            if (std::isinf(value_table[k]))
                ASSERT_EQ(value_table[k], distances[k]);
            else
                ASSERT_NEAR(value_table[k], distances[k], 0.001)
                    << "Distances do not match pdb distances!";
        }
    }
}

TEST(MnSTests, test_projection_distances2)
{
    utils::LogProxy log(std::make_shared<utils::Log>(utils::Verbosity::SILENT));

    std::ifstream labels_file(get_test_resource("mns_tests/bw2_labels.json"));
    const auto labels = json::read<Labels>(labels_file);

    for (int i = 0; i != 5; ++i) {
        for (int j = i + 1; j < 5; ++j) {
            std::ifstream ts_file(get_test_resource(
                std::format("mns_tests/bw2_ts_{}{}.json", i, j)));
            auto ts = json::read<TransitionSystem>(ts_file);

            std::ifstream d_file(get_test_resource(
                std::format("mns_tests/bw2_ts_{}{}_distances.json", i, j)));
            auto value_table = json::read<std::vector<value_t>>(d_file);

            std::vector distances(ts.get_size(), -INFINITE_VALUE);
            compute_goal_distances(
                labels,
                DEFAULT_TERMINATION_COSTS,
                ts,
                distances);

            for (size_t k = 0; k != value_table.size(); ++k) {
                if (std::isinf(value_table[k]))
                    ASSERT_EQ(value_table[k], distances[k]);
                else
                    ASSERT_NEAR(value_table[k], distances[k], 0.001)
                        << "Distances do not match for pattern {" << i << ", "
                        << j << "} and state " << k << " !";
            }
        }
    }
}

TEST(MnSTests, test_projection_distances3)
{
    utils::LogProxy log(std::make_shared<utils::Log>(utils::Verbosity::SILENT));

    std::ifstream labels_file(get_test_resource("mns_tests/bw3_labels.json"));
    const auto labels = json::read<Labels>(labels_file);

    std::ifstream ts_file(get_test_resource("mns_tests/bw3_ts_0123456.json"));
    auto ts = json::read<TransitionSystem>(ts_file);

    std::ifstream d_file(
        get_test_resource("mns_tests/bw3_ts_0123456_distances.json"));
    auto value_table = json::read<std::vector<value_t>>(d_file);

    std::vector distances(ts.get_size(), -INFINITE_VALUE);
    compute_goal_distances(labels, DEFAULT_TERMINATION_COSTS, ts, distances);

    for (size_t k = 0; k != value_table.size(); ++k) {
        if (std::isinf(value_table[k]))
            ASSERT_EQ(value_table[k], distances[k]);
        else
            ASSERT_NEAR(value_table[k], distances[k], 0.001)
                << "Distances do not match pdb distances!";
    }
}

TEST(MnSTests, test_bisimulation_distance_preserved)
{
    utils::LogProxy log(std::make_shared<utils::Log>(utils::Verbosity::SILENT));

    std::ifstream labels_file(get_test_resource("mns_tests/bw3_labels.json"));
    const auto labels = json::read<Labels>(labels_file);

    std::ifstream ts_file(get_test_resource("mns_tests/bw3_ts_0123456.json"));
    auto ts = json::read<TransitionSystem>(ts_file);

    Distances distances;
    distances
        .compute_distances(labels, DEFAULT_TERMINATION_COSTS, ts, false, log);

    ShrinkStrategyBisimulation bisimulation(
        ShrinkStrategyBisimulation::AtLimit::RETURN,
        false);

    auto eq_relation = bisimulation.compute_equivalence_relation(
        labels,
        ts,
        distances,
        std::numeric_limits<int>::max(),
        log);

    std::vector<int> abs_mapping(ts.get_size());
    for (size_t i = 0; i != eq_relation.size(); ++i) {
        for (const auto& eq_class = eq_relation[i]; int state : eq_class) {
            abs_mapping[state] = static_cast<int>(i);
        }
    }

    ts.apply_abstraction(labels, eq_relation, abs_mapping, log);

    std::vector new_distances(ts.get_size(), -INFINITE_VALUE);
    compute_goal_distances(
        labels,
        DEFAULT_TERMINATION_COSTS,
        ts,
        new_distances);

    auto old_distances = distances.extract_goal_distances();

    for (size_t k = 0; k != old_distances.size(); ++k) {
        if (std::isinf(old_distances[k]))
            ASSERT_EQ(old_distances[k], new_distances[abs_mapping[k]]);
        else
            ASSERT_NEAR(old_distances[k], new_distances[abs_mapping[k]], 0.001)
                << "Distance of state " << k << " not preserved!";
    }
}

TEST(MnSTests, test_prune_solvable)
{
    utils::LogProxy log(std::make_shared<utils::Log>(utils::Verbosity::SILENT));

    std::ifstream labels_file(get_test_resource("mns_tests/bw3_labels.json"));
    const auto labels = json::read<Labels>(labels_file);

    std::ifstream e_file(get_test_resource("mns_tests/bw3_ts_0123456.json"));
    auto ts = json::read<TransitionSystem>(e_file);

    Distances distances;
    distances
        .compute_distances(labels, DEFAULT_TERMINATION_COSTS, ts, false, log);

    PruneStrategySolvable prune;
    auto eq_relation = prune.compute_pruning_abstraction(ts, distances, log);

    std::vector abs_mapping(ts.get_size(), PRUNED_STATE);
    for (size_t i = 0; i != eq_relation.size(); ++i) {
        for (const auto& eq_class = eq_relation[i]; int state : eq_class) {
            abs_mapping[state] = static_cast<int>(i);
        }
    }

    ts.apply_abstraction(labels, eq_relation, abs_mapping, log);

    std::vector new_distances(ts.get_size(), -INFINITE_VALUE);
    compute_goal_distances(
        labels,
        DEFAULT_TERMINATION_COSTS,
        ts,
        new_distances);

    auto old_distances = distances.extract_goal_distances();

    auto is_infinite = [](value_t value) { return value == INFINITE_VALUE; };
    ASSERT_TRUE(std::ranges::none_of(new_distances, is_infinite));

    for (size_t k = 0; k != old_distances.size(); ++k) {
        if (std::isinf(old_distances[k]))
            ASSERT_TRUE(abs_mapping[k] == PRUNED_STATE);
        else
            ASSERT_NEAR(old_distances[k], new_distances[abs_mapping[k]], 0.0001)
                << "Distance of state " << k << " not preserved!";
    }
}

TEST(MnSTests, test_prune_alive)
{
    utils::LogProxy log(std::make_shared<utils::Log>(utils::Verbosity::SILENT));

    std::ifstream labels_file(get_test_resource("mns_tests/bw3_labels.json"));
    const auto labels = json::read<Labels>(labels_file);

    std::ifstream e_file(get_test_resource("mns_tests/bw3_ts_0123456.json"));
    auto ts = json::read<TransitionSystem>(e_file);

    Distances distances;
    distances
        .compute_distances(labels, DEFAULT_TERMINATION_COSTS, ts, true, log);

    auto prune = create_prune_strategy_alive();
    auto eq_relation = prune->compute_pruning_abstraction(ts, distances, log);

    std::vector abs_mapping(ts.get_size(), PRUNED_STATE);
    for (size_t i = 0; i != eq_relation.size(); ++i) {
        for (const auto& eq_class = eq_relation[i]; int state : eq_class) {
            abs_mapping[state] = static_cast<int>(i);
        }
    }

    ts.apply_abstraction(labels, eq_relation, abs_mapping, log);

    std::vector new_distances(ts.get_size(), -INFINITE_VALUE);
    compute_goal_distances(
        labels,
        DEFAULT_TERMINATION_COSTS,
        ts,
        new_distances);

    auto old_distances = distances.extract_goal_distances();

    auto is_infinite = [](value_t value) { return value == INFINITE_VALUE; };
    ASSERT_TRUE(std::ranges::none_of(new_distances, is_infinite));

    for (size_t k = 0; k != old_distances.size(); ++k) {
        if (!distances.is_alive(k))
            ASSERT_TRUE(abs_mapping[k] == PRUNED_STATE);
        else
            ASSERT_NEAR(old_distances[k], new_distances[abs_mapping[k]], 0.0001)
                << "Distance of state " << k << " not preserved!";
    }
}

TEST(MnSTests, test_prune_reachable)
{
    utils::LogProxy log(std::make_shared<utils::Log>(utils::Verbosity::SILENT));

    std::ifstream labels_file(get_test_resource("mns_tests/bw3_labels.json"));
    const auto labels = json::read<Labels>(labels_file);

    std::ifstream e_file(get_test_resource("mns_tests/bw3_ts_0123456.json"));
    auto ts = json::read<TransitionSystem>(e_file);

    Distances distances;
    distances
        .compute_distances(labels, DEFAULT_TERMINATION_COSTS, ts, false, log);

    std::vector<bool> is_reachable(ts.get_size(), false);
    compute_forward_reachability(ts, [](int) { return false; }, is_reachable);

    PruneStrategyReachable prune;
    auto eq_relation = prune.compute_pruning_abstraction(ts, distances, log);

    std::vector abs_mapping(ts.get_size(), PRUNED_STATE);
    for (size_t i = 0; i != eq_relation.size(); ++i) {
        for (const auto& eq_class = eq_relation[i]; int state : eq_class) {
            abs_mapping[state] = static_cast<int>(i);
        }
    }

    ts.apply_abstraction(labels, eq_relation, abs_mapping, log);

    std::vector new_distances(ts.get_size(), -INFINITE_VALUE);
    compute_goal_distances(
        labels,
        DEFAULT_TERMINATION_COSTS,
        ts,
        new_distances);

    auto old_distances = distances.extract_goal_distances();

    for (size_t k = 0; k != old_distances.size(); ++k) {
        if (!is_reachable[k])
            ASSERT_TRUE(abs_mapping[k] == PRUNED_STATE);
        else if (std::isinf(old_distances[k]))
            ASSERT_TRUE(std::isinf(new_distances[abs_mapping[k]]))
                << "Distance of state " << k << " not preserved!";
        else
            ASSERT_NEAR(old_distances[k], new_distances[abs_mapping[k]], 0.0001)
                << "Distance of state " << k << " not preserved!";
    }
}

TEST(MnSTests, test_label_reduction)
{
    BlocksWorldFactIndex fact_index(2);
    BlocksWorldOperatorIndex operator_index(fact_index);

    auto task = create_probabilistic_blocksworld_task(
        fact_index,
        operator_index,
        {{0, 1}},
        {{0, 1}},
        1,
        1,
        1,
        1);

    utils::LogProxy log(std::make_shared<utils::Log>(utils::Verbosity::SILENT));
    FactoredTransitionSystem fts =
        create_factored_transition_system(to_refs(task), log);

    int index =
        fts.merge(
               0,
               fts.merge(
                      1,
                      fts.merge(2, fts.merge(3, 4, log).merge_index, log)
                          .merge_index,
                      log)
                   .merge_index,
               log)
            .merge_index;

    utils::RandomNumberGenerator rng(42);

    LabelReduction label_reduction(
        to_refs(task),
        true,
        true,
        LabelReductionMethod::ALL_TRANSITION_SYSTEMS,
        LabelReductionSystemOrder::REGULAR,
        rng);

    auto& ts = fts.get_transition_system(index);
    std::vector old_distances(ts.get_size(), -INFINITE_VALUE);
    compute_goal_distances(
        fts.get_labels(),
        fts.get_termination_costs(),
        ts,
        old_distances);

    label_reduction.reduce(0, 0, fts, log);

    std::vector new_distances(ts.get_size(), -INFINITE_VALUE);
    compute_goal_distances(
        fts.get_labels(),
        fts.get_termination_costs(),
        ts,
        new_distances);

    for (size_t k = 0; k != old_distances.size(); ++k) {
        if (old_distances[k] == INFINITE_VALUE)
            ASSERT_TRUE(new_distances[k] == INFINITE_VALUE);
        else
            ASSERT_NEAR(old_distances[k], new_distances[k], 0.0001)
                << "Distance of state " << k << " not preserved!";
    }
}

/*
  The state a reaches the goal g or the dead end b with probability 0.5 each, so
  a and b both have the goal distance infinity. Combining a and b makes the
  combined state solvable, since its only transition leads to the goal or back
  to itself. Its goal distance must therefore be recomputed instead of being
  taken over from a and b.
*/
TEST(MnSTests, test_combine_dead_ends_distances)
{
    enum { A, B, G };

    utils::LogProxy log(std::make_shared<utils::Log>(utils::Verbosity::SILENT));

    std::istringstream labels_stream(R"({
        "label_infos": [{"cost": 1, "probabilities": [0.5, 0.5]}],
        "max_num_labels": 1,
        "num_active_labels": 1
    })");
    const auto labels = json::read<Labels>(labels_stream);

    std::istringstream ts_stream(R"({
        "incorporated_variables": [0],
        "label_to_local_label": [0],
        "local_label_infos": [{
            "labels": [0],
            "transitions": [{"src": 0, "targets": [2, 1]}],
            "cost": 1
        }],
        "init_state": 0,
        "goal_states": [false, false, true]
    })");
    auto ts = json::read<TransitionSystem>(ts_stream);

    Distances distances;
    distances
        .compute_distances(labels, DEFAULT_TERMINATION_COSTS, ts, false, log);

    ASSERT_EQ(distances.get_goal_distance(A), INFINITE_VALUE);
    ASSERT_EQ(distances.get_goal_distance(B), INFINITE_VALUE);
    ASSERT_EQ(distances.get_goal_distance(G), 0_vt);

    // Combine a and b into the abstract state 0, g becomes the abstract
    // state 1.
    const StateEquivalenceRelation eq_relation{{A, B}, {G}};
    const std::vector abs_mapping{0, 0, 1};

    ts.apply_abstraction(labels, eq_relation, abs_mapping, log);
    distances.apply_abstraction(
        labels,
        DEFAULT_TERMINATION_COSTS,
        ts,
        eq_relation,
        false,
        log);

    ASSERT_NEAR(distances.get_goal_distance(0), 2_vt, 0.001)
        << "Goal distance of the combined dead ends not recomputed!";
    ASSERT_EQ(distances.get_goal_distance(1), 0_vt);
}

/*
  The state a reaches the goal g with cost 1, the state b is a dead end. With a
  finite non-goal termination cost n, b terminates with cost n instead of being
  unsolvable. The goal state g may also represent non-goal states, so it
  terminates with cost min(g, n).
*/
TEST(MnSTests, test_termination_costs_distances)
{
    enum { A, B, G };

    utils::LogProxy log(std::make_shared<utils::Log>(utils::Verbosity::SILENT));

    std::istringstream labels_stream(R"({
        "label_infos": [{"cost": 1, "probabilities": [1]}],
        "max_num_labels": 1,
        "num_active_labels": 1
    })");
    const auto labels = json::read<Labels>(labels_stream);

    std::istringstream ts_stream(R"({
        "incorporated_variables": [0],
        "label_to_local_label": [0],
        "local_label_infos": [{
            "labels": [0],
            "transitions": [{"src": 0, "targets": [2]}],
            "cost": 1
        }],
        "init_state": 0,
        "goal_states": [false, false, true]
    })");
    const auto ts = json::read<TransitionSystem>(ts_stream);

    std::vector<value_t> distances(ts.get_size());

    compute_goal_distances(
        labels,
        {.non_goal_termination_cost = 10_vt, .goal_termination_cost = 2_vt},
        ts,
        distances);

    ASSERT_NEAR(distances[A], 3_vt, 0.001);
    ASSERT_NEAR(distances[B], 10_vt, 0.001);
    ASSERT_NEAR(distances[G], 2_vt, 0.001);

    compute_goal_distances(
        labels,
        {.non_goal_termination_cost = 1_vt, .goal_termination_cost = 2_vt},
        ts,
        distances);

    ASSERT_NEAR(distances[A], 1_vt, 0.001);
    ASSERT_NEAR(distances[B], 1_vt, 0.001);
    ASSERT_NEAR(distances[G], 1_vt, 0.001);
}
