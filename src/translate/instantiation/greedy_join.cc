#include "translate/instantiation/greedy_join.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iterator>
#include <map>
#include <set>
#include <span>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

/*
  The greedy join of rules. It shares the header of split_rules, which uses
  it.
*/

namespace translate::instantiation {

namespace {

// Keeps track of the number of times each variable appears in a list of
// symbolic atoms.
class OccurrencesTracker {
    std::map<std::string, int> occurrences;

public:
    explicit OccurrencesTracker(const Rule& rule)
    {
        update(rule.effect, +1);
        for (const DatalogAtom& condition : rule.conditions) {
            update(condition, +1);
        }
    }

    void update(const DatalogAtom& symatom, int delta)
    {
        for (const std::string& var : symatom.args) {
            if (!is_variable(var)) {
                continue;
            }
            int& count = occurrences[var];
            count += delta;
            assert(count >= 0);
            if (count == 0) {
                occurrences.erase(var);
            }
        }
    }

    std::set<std::string> variables() const
    {
        std::set<std::string> result;
        for (const auto& [var, count] : occurrences) {
            result.insert(var);
        }
        return result;
    }
};

using JoinCost = std::tuple<std::size_t, std::size_t, long long>;

class CostMatrix {
    std::vector<DatalogAtom> joinees;

    // Row i holds the costs of joining joinee i with joinees 0, ..., i - 1.
    std::vector<std::vector<JoinCost>> cost_matrix;

public:
    explicit CostMatrix(const std::vector<DatalogAtom>& joinees)
    {
        for (const DatalogAtom& joinee : joinees) {
            add_entry(joinee);
        }
    }

    void add_entry(const DatalogAtom& joinee)
    {
        std::vector<JoinCost> new_row;
        new_row.reserve(joinees.size());
        for (const DatalogAtom& other : joinees) {
            new_row.push_back(compute_join_cost(joinee, other));
        }
        cost_matrix.push_back(std::move(new_row));
        joinees.push_back(joinee);
    }

    std::pair<DatalogAtom, DatalogAtom> remove_min_pair()
    {
        const auto [left_index, right_index] = find_min_pair();
        assert(left_index > right_index);
        std::pair result{joinees[left_index], joinees[right_index]};
        delete_entry(left_index);
        delete_entry(right_index);
        return result;
    }

    bool can_join() const
    {
        return joinees.size() >= 2;
    }

private:
    void delete_entry(std::size_t index)
    {
        for (std::size_t row = index + 1; row < cost_matrix.size(); ++row) {
            cost_matrix[row].erase(cost_matrix[row].begin() + index);
        }
        cost_matrix.erase(cost_matrix.begin() + index);
        joinees.erase(joinees.begin() + index);
    }

    std::pair<std::size_t, std::size_t> find_min_pair() const
    {
        assert(joinees.size() >= 2);
        const JoinCost* min_cost = nullptr;
        std::pair<std::size_t, std::size_t> result;
        for (std::size_t i = 0; i != cost_matrix.size(); ++i) {
            for (std::size_t j = 0; j != cost_matrix[i].size(); ++j) {
                if (!min_cost || cost_matrix[i][j] < *min_cost) {
                    min_cost = &cost_matrix[i][j];
                    result = {i, j};
                }
            }
        }
        return result;
    }

    static JoinCost compute_join_cost(
        const DatalogAtom& left_joinee,
        const DatalogAtom& right_joinee)
    {
        std::set<std::string> left_vars =
            get_variables(std::span(&left_joinee, 1));
        std::set<std::string> right_vars =
            get_variables(std::span(&right_joinee, 1));
        if (left_vars.size() > right_vars.size()) {
            std::swap(left_vars, right_vars);
        }
        const auto num_common = static_cast<std::size_t>(std::ranges::count_if(
            left_vars,
            [&](const std::string& var) { return right_vars.contains(var); }));
        return {left_vars.size() - num_common,
                right_vars.size() - num_common,
                -static_cast<long long>(num_common)};
    }
};

class ResultList {
    DatalogAtom final_effect;
    std::vector<Rule> result;
    PredicateNameGenerator& name_generator;

public:
    ResultList(const Rule& rule, PredicateNameGenerator& name_generator)
        : final_effect(rule.effect)
        , name_generator(name_generator)
    {
    }

    std::vector<Rule> get_result()
    {
        result.back().effect = std::move(final_effect);
        return std::move(result);
    }

    DatalogAtom add_rule(
        RuleType type,
        std::vector<DatalogAtom> conditions,
        const std::set<std::string>& effect_vars)
    {
        DatalogAtom effect{.predicate =
                               DatalogPredicate::named(name_generator.next()),
                           .args = std::vector<std::string>(
                               effect_vars.begin(),
                               effect_vars.end())};
        result.push_back(
            {.conditions = std::move(conditions),
             .effect = effect,
             .type = type});
        return effect;
    }
};

std::set<std::string> get_args(const DatalogAtom& atom)
{
    return {atom.args.begin(), atom.args.end()};
}

} // namespace

std::vector<Rule> greedy_join(Rule rule, PredicateNameGenerator& name_generator)
{
    assert(rule.conditions.size() >= 2);
    CostMatrix cost_matrix(rule.conditions);
    OccurrencesTracker occurrences(rule);
    ResultList result(rule, name_generator);

    while (cost_matrix.can_join()) {
        auto [left, right] = cost_matrix.remove_min_pair();
        std::vector<DatalogAtom> joinees{std::move(left), std::move(right)};
        for (const DatalogAtom& joinee : joinees) {
            occurrences.update(joinee, -1);
        }

        const std::set<std::string> left_args = get_args(joinees[0]);
        const std::set<std::string> right_args = get_args(joinees[1]);
        std::set<std::string> common_vars;
        std::ranges::set_intersection(
            left_args,
            right_args,
            std::inserter(common_vars, common_vars.end()));
        std::set<std::string> condition_vars;
        std::ranges::set_union(
            left_args,
            right_args,
            std::inserter(condition_vars, condition_vars.end()));
        std::set<std::string> effect_vars;
        std::ranges::set_intersection(
            occurrences.variables(),
            condition_vars,
            std::inserter(effect_vars, effect_vars.end()));
        std::set<std::string> kept_vars;
        std::ranges::set_union(
            effect_vars,
            common_vars,
            std::inserter(kept_vars, kept_vars.end()));

        for (DatalogAtom& joinee : joinees) {
            const std::set<std::string> joinee_vars = get_args(joinee);
            std::set<std::string> retained_vars;
            std::ranges::set_intersection(
                joinee_vars,
                kept_vars,
                std::inserter(retained_vars, retained_vars.end()));
            if (retained_vars != joinee_vars) {
                joinee =
                    result.add_rule(RuleType::PROJECT, {joinee}, retained_vars);
            }
        }
        const DatalogAtom joint_condition =
            result.add_rule(RuleType::JOIN, std::move(joinees), effect_vars);
        cost_matrix.add_entry(joint_condition);
        occurrences.update(joint_condition, +1);
    }

    return result.get_result();
}

} // namespace translate::instantiation
