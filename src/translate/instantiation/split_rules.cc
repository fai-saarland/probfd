#include "translate/instantiation/split_rules.h"

#include "translate/instantiation/greedy_join.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <map>
#include <numeric>
#include <set>
#include <string>
#include <utility>

namespace translate::instantiation {

namespace {

/*
  The components of the conditions that are connected by common variables,
  each sorted, in sorted order. Equal conditions are one node of the
  graph.
*/
std::vector<std::vector<DatalogAtom>>
get_connected_conditions(const std::vector<DatalogAtom>& conditions)
{
    std::vector<const DatalogAtom*> nodes;
    std::vector<std::size_t> node_of_condition;
    node_of_condition.reserve(conditions.size());
    for (const DatalogAtom& condition : conditions) {
        const auto node = std::ranges::find_if(nodes, [&](const auto* other) {
            return *other == condition;
        });
        node_of_condition.push_back(
            static_cast<std::size_t>(node - nodes.begin()));
        if (node == nodes.end()) {
            nodes.push_back(&condition);
        }
    }

    // Union-find over the nodes.
    std::vector<std::size_t> parent(nodes.size());
    std::iota(parent.begin(), parent.end(), std::size_t{0});
    const auto find = [&](std::size_t node) {
        while (parent[node] != node) {
            node = parent[node] = parent[parent[node]];
        }
        return node;
    };

    // Connect conditions with a common variable.
    std::map<std::string, std::size_t> first_node_of_var;
    for (std::size_t i = 0; i != conditions.size(); ++i) {
        for (const std::string& var : conditions[i].args) {
            if (!is_variable(var)) {
                continue;
            }
            const auto [first, inserted] =
                first_node_of_var.try_emplace(var, node_of_condition[i]);
            if (!inserted) {
                parent[find(node_of_condition[i])] = find(first->second);
            }
        }
    }

    std::map<std::size_t, std::vector<DatalogAtom>> components_by_root;
    for (std::size_t node = 0; node != nodes.size(); ++node) {
        components_by_root[find(node)].push_back(*nodes[node]);
    }
    std::vector<std::vector<DatalogAtom>> components;
    components.reserve(components_by_root.size());
    for (auto& [root, component] : components_by_root) {
        std::ranges::sort(component);
        components.push_back(std::move(component));
    }
    std::ranges::sort(components);
    return components;
}

Rule project_rule(
    const Rule& rule,
    std::vector<DatalogAtom> conditions,
    PredicateNameGenerator& name_generator)
{
    std::string predicate = name_generator.next();
    const std::set<std::string> condition_variables = get_variables(conditions);
    std::set<std::string> effect_variables;
    for (const std::string& arg : rule.effect.args) {
        if (condition_variables.contains(arg)) {
            effect_variables.insert(arg);
        }
    }
    return {
        .conditions = std::move(conditions),
        .effect = {.predicate = DatalogPredicate::named(std::move(predicate)),
                   .args = std::vector<std::string>(
                       effect_variables.begin(),
                       effect_variables.end())}};
}

std::vector<Rule>
split_into_binary_rules(Rule rule, PredicateNameGenerator& name_generator)
{
    if (rule.conditions.size() <= 1) {
        rule.type = RuleType::PROJECT;
        return {std::move(rule)};
    }
    return greedy_join(std::move(rule), name_generator);
}

} // namespace

std::vector<Rule> split_rule(Rule rule, PredicateNameGenerator& name_generator)
{
    std::vector<DatalogAtom> important_conditions;
    std::vector<DatalogAtom> trivial_conditions;
    for (DatalogAtom& condition : rule.conditions) {
        if (std::ranges::any_of(condition.args, is_variable)) {
            important_conditions.push_back(std::move(condition));
        } else {
            trivial_conditions.push_back(std::move(condition));
        }
    }

    std::vector<std::vector<DatalogAtom>> components =
        get_connected_conditions(important_conditions);
    if (components.size() == 1 && trivial_conditions.empty()) {
        // Restore the conditions, which are all important.
        rule.conditions = std::move(important_conditions);
        return split_into_binary_rules(std::move(rule), name_generator);
    }

    std::vector<Rule> projected_rules;
    projected_rules.reserve(components.size());
    for (std::vector<DatalogAtom>& conditions : components) {
        projected_rules.push_back(
            project_rule(rule, std::move(conditions), name_generator));
    }

    std::vector<Rule> result;
    std::vector<DatalogAtom> conditions;
    conditions.reserve(projected_rules.size());
    for (Rule& projected_rule : projected_rules) {
        conditions.push_back(projected_rule.effect);
        std::vector<Rule> split =
            split_into_binary_rules(std::move(projected_rule), name_generator);
        result.insert(
            result.end(),
            std::make_move_iterator(split.begin()),
            std::make_move_iterator(split.end()));
    }

    conditions.insert(
        conditions.end(),
        std::make_move_iterator(trivial_conditions.begin()),
        std::make_move_iterator(trivial_conditions.end()));
    const RuleType type =
        conditions.size() >= 2 ? RuleType::PRODUCT : RuleType::PROJECT;
    result.push_back(
        {.conditions = std::move(conditions),
         .effect = std::move(rule.effect),
         .type = type});
    return result;
}

} // namespace translate::instantiation
