#include "translate/variable_order.h"

#include "translate/common/rational.h"
#include "translate/common/sccs.h"
#include "translate/sas_tasks.h"

#include <algorithm>
#include <cstdint>
#include <deque>
#include <iterator>
#include <map>
#include <optional>
#include <print>
#include <ranges>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace translate {

namespace {

/*
  The weight that each arc to a goal variable in an SCC adds to the incoming
  weight of the variable, so that goal variables come last.
*/
constexpr std::int64_t GOAL_WEIGHT = 100000;

// An arc of a subgraph of the causal graph with its weight.
struct WeightedEdge {
    int target;
    common::Rational cost;

    // Whether the target is a goal variable.
    bool to_goal;
};

using WeightedEdges = std::vector<WeightedEdge>;

/*
  Orders the nodes of an SCC of the causal graph by greedily picking a node
  with the smallest weight of incoming arcs and removing its arcs. The input
  order breaks ties. An arc to a goal variable adds GOAL_WEIGHT, which stays
  when the arc is removed.
*/
std::vector<int> max_dag(
    const std::unordered_map<int, WeightedEdges>& weighted_graph,
    const std::vector<int>& input_order)
{
    std::unordered_map<int, common::Rational> incoming_weights;
    for (const int node : input_order) {
        for (const auto& [target, cost, to_goal] : weighted_graph.at(node)) {
            incoming_weights[target] += cost;
            if (to_goal) {
                incoming_weights[target] += GOAL_WEIGHT;
            }
        }
    }

    /*
      The nodes by their incoming weights, with lazy deletion: a node can
      have stale entries with higher weights.
    */
    std::map<common::Rational, std::deque<int>> weight_to_nodes;
    for (const int node : input_order) {
        weight_to_nodes[incoming_weights[node]].push_back(node);
    }

    std::unordered_set<int> done;
    std::vector<int> result;
    while (!weight_to_nodes.empty()) {
        const auto min_entry = weight_to_nodes.begin();
        const common::Rational min_key = min_entry->first;
        std::deque<int>& entries = min_entry->second;
        std::optional<int> min_elem;
        while (!entries.empty() && (!min_elem || done.contains(*min_elem) ||
                                    min_key > incoming_weights[*min_elem])) {
            min_elem = entries.front();
            entries.pop_front();
        }
        if (entries.empty()) {
            weight_to_nodes.erase(min_entry);
        }
        if (!min_elem || done.contains(*min_elem) ||
            min_key > incoming_weights[*min_elem]) {
            continue;
        }
        done.insert(*min_elem);
        result.push_back(*min_elem);
        for (const auto& [target, cost, to_goal] :
             weighted_graph.at(*min_elem)) {
            if (done.contains(target) || cost == common::Rational(0)) {
                continue;
            }
            common::Rational& in_weight = incoming_weights[target];
            in_weight -= cost;
            weight_to_nodes[in_weight].push_back(target);
        }
    }
    return result;
}

/*
  The causal graph with arcs from the variables of the conditions to the
  variables of the effects, weighted by their probabilities.
*/
class CausalGraph {
    // The weights of the arcs from each variable, by target.
    std::vector<std::map<int, common::Rational>> weighted_graph;

    // The predecessors of each variable, in ascending order.
    std::vector<std::vector<int>> predecessor_graph;

    std::vector<FactPair> goal;

    void add_arc(int source, int target, const common::Rational& weight)
    {
        if (source != target) {
            weighted_graph[static_cast<std::size_t>(source)][target] += weight;
        }
    }

    bool is_goal_variable(int var) const
    {
        return std::ranges::contains(goal | views::vars, var);
    }

public:
    explicit CausalGraph(const SASTask& sas_task)
        : weighted_graph(sas_task.variables.ranges.size())
        , predecessor_graph(sas_task.variables.ranges.size())
        , goal(sas_task.goal.pairs)
    {
        /*
          Each operator contributes to an arc the total probability that
          the dependency triggers. A source variable can be counted several
          times.
        */
        for (const SASOperator& op : sas_task.operators) {
            for (const SASOutcome& outcome : op.outcomes) {
                for (const auto& [fact, condition] : outcome.cond_eff) {
                    const int target = fact.var;
                    for (const int source : op.precondition | views::vars) {
                        add_arc(source, target, outcome.probability);
                    }
                    for (const int source : condition | views::vars) {
                        add_arc(source, target, outcome.probability);
                    }
                }
            }
        }
        for (const SASAxiom& axiom : sas_task.axioms) {
            for (const int source : axiom.condition | views::vars) {
                add_arc(source, axiom.effect.var, common::Rational(1));
            }
        }

        // The predecessors are built from the arcs, because this is faster
        // than inserting them into sets in add_arc.
        for (std::size_t source = 0; source != weighted_graph.size();
             ++source) {
            for (const auto& target :
                 weighted_graph[source] | std::views::keys) {
                predecessor_graph[static_cast<std::size_t>(target)].push_back(
                    static_cast<int>(source));
            }
        }
    }

    // Orders the SCCs topologically and the variables in each SCC by max_dag.
    std::vector<int> get_ordering() const
    {
        std::vector<std::vector<int>> unweighted_graph;
        unweighted_graph.reserve(weighted_graph.size());
        for (const std::map<int, common::Rational>& targets : weighted_graph) {
            std::vector<int>& successors = unweighted_graph.emplace_back();
            successors.reserve(targets.size());
            for (const auto& target : targets | std::views::keys) {
                successors.push_back(target);
            }
        }

        std::vector<int> ordering;
        for (const std::vector<int>& scc :
             common::get_sccs_adjacency_list(unweighted_graph)) {
            if (scc.size() == 1) {
                ordering.push_back(scc.front());
                continue;
            }
            // The subgraph of the SCC, which is made acyclic.
            std::unordered_map<int, WeightedEdges> subgraph;
            for (const int var : scc) {
                WeightedEdges& subgraph_edges = subgraph[var];
                for (const auto& [target, cost] :
                     weighted_graph[static_cast<std::size_t>(var)]) {
                    if (!std::ranges::contains(scc, target)) {
                        continue;
                    }
                    subgraph_edges.push_back(
                        {.target = target,
                         .cost = cost,
                         .to_goal = is_goal_variable(target)});
                }
            }
            std::ranges::copy(
                max_dag(subgraph, scc),
                std::back_inserter(ordering));
        }
        return ordering;
    }

    // Whether the goal depends on each variable.
    std::vector<bool> calculate_important_vars() const
    {
        std::vector<bool> necessary(weighted_graph.size(), false);
        std::vector<int> stack;
        for (const int var : goal | views::vars) {
            if (!necessary[static_cast<std::size_t>(var)]) {
                necessary[static_cast<std::size_t>(var)] = true;
                stack.push_back(var);
            }
        }
        while (!stack.empty()) {
            const int node = stack.back();
            stack.pop_back();
            for (const int pred :
                 predecessor_graph[static_cast<std::size_t>(node)]) {
                if (!necessary[static_cast<std::size_t>(pred)]) {
                    necessary[static_cast<std::size_t>(pred)] = true;
                    stack.push_back(pred);
                }
            }
        }
        return necessary;
    }
};

/*
  Applies the order of the variables to the task and removes the variables
  that it does not contain. The renamed conditions and effects are sorted
  again.
*/
class VariableOrder {
    const std::vector<int>& ordering;

    // The new number of each variable, or -1.
    std::vector<int> new_var;

    std::optional<FactPair> translate(const FactPair& fact) const
    {
        const int var = new_var[static_cast<std::size_t>(fact.var)];
        if (var == -1) {
            return std::nullopt;
        }
        return FactPair{.var = var, .value = fact.value};
    }

    // The renamed pairs, sorted.
    std::vector<FactPair>
    translate_pairs(const std::vector<FactPair>& pairs) const
    {
        std::vector<FactPair> result;
        for (const FactPair& pair : pairs) {
            if (const std::optional<FactPair> new_pair = translate(pair)) {
                result.push_back(*new_pair);
            }
        }
        std::ranges::sort(result);
        return result;
    }

public:
    VariableOrder(const std::vector<int>& ordering, std::size_t num_variables)
        : ordering(ordering)
        , new_var(num_variables, -1)
    {
        for (std::size_t i = 0; i != ordering.size(); ++i) {
            new_var[static_cast<std::size_t>(ordering[i])] =
                static_cast<int>(i);
        }
    }

    void apply_to_task(SASTask& sas_task, bool filter_unimportant_ops) const
    {
        apply_to_variables(sas_task.variables);
        apply_to_init(sas_task.init);
        apply_to_goal(sas_task.goal);
        apply_to_mutexes(sas_task.mutexes);
        apply_to_operators(sas_task.operators, filter_unimportant_ops);
        apply_to_axioms(sas_task.axioms);
    }

private:
    void apply_to_variables(SASVariables& variables) const
    {
        SASVariables new_variables;
        for (const int var : ordering) {
            const auto variable = static_cast<std::size_t>(var);
            new_variables.ranges.push_back(variables.ranges[variable]);
            new_variables.axiom_layers.push_back(
                variables.axiom_layers[variable]);
            new_variables.value_names.push_back(
                std::move(variables.value_names[variable]));
        }
        variables = std::move(new_variables);
    }

    void apply_to_init(SASInit& init) const
    {
        std::vector<int> values;
        values.reserve(ordering.size());
        for (const int var : ordering) {
            values.push_back(init.values[static_cast<std::size_t>(var)]);
        }
        init.values = std::move(values);
    }

    void apply_to_goal(SASGoal& goal) const
    {
        goal.pairs = translate_pairs(goal.pairs);
    }

    void apply_to_mutexes(std::vector<SASMutexGroup>& mutexes) const
    {
        std::vector<SASMutexGroup> new_mutexes;
        for (SASMutexGroup& group : mutexes) {
            std::vector<FactPair> facts = translate_pairs(group.facts);
            const bool several_variables =
                std::ranges::any_of(facts | views::vars, [&](int var) {
                    return var != facts.front().var;
                });
            if (several_variables) {
                group.facts = std::move(facts);
                new_mutexes.push_back(std::move(group));
            }
        }
        std::println(
            "{} of {} mutex groups necessary.",
            new_mutexes.size(),
            mutexes.size());
        mutexes = std::move(new_mutexes);
    }

    void apply_to_operators(
        std::vector<SASOperator>& operators,
        bool filter_unimportant_ops) const
    {
        std::vector<SASOperator> new_operators;
        for (SASOperator& op : operators) {
            op.precondition = translate_pairs(op.precondition);
            for (SASOutcome& outcome : op.outcomes) {
                std::vector<SASEffect> cond_eff;
                for (const auto& [fact, condition] : outcome.cond_eff) {
                    if (const auto tfact = translate(fact)) {
                        cond_eff.push_back(
                            {.fact = *tfact,
                             .condition = translate_pairs(condition)});
                    }
                }
                outcome = SASOutcome(outcome.probability, std::move(cond_eff));
            }

            // An operator is unimportant if all its effects are removed.
            if (!filter_unimportant_ops ||
                std::ranges::any_of(op.outcomes, [](const SASOutcome& outcome) {
                    return !outcome.cond_eff.empty();
                })) {
                new_operators.push_back(std::move(op));
            }
        }
        std::println(
            "{} of {} operators necessary.",
            new_operators.size(),
            operators.size());
        operators = std::move(new_operators);
    }

    void apply_to_axioms(std::vector<SASAxiom>& axioms) const
    {
        std::vector<SASAxiom> new_axioms;
        for (SASAxiom& axiom : axioms) {
            if (const std::optional<FactPair> effect =
                    translate(axiom.effect)) {
                axiom.condition = translate_pairs(axiom.condition);
                axiom.effect = *effect;
                new_axioms.push_back(std::move(axiom));
            }
        }
        std::println(
            "{} of {} axiom rules necessary.",
            new_axioms.size(),
            axioms.size());
        axioms = std::move(new_axioms);
    }
};

} // namespace

void find_and_apply_variable_order(
    SASTask& sas_task,
    bool reorder_vars,
    bool filter_unimportant_vars,
    bool filter_unimportant_ops)
{
    if (!reorder_vars && !filter_unimportant_vars) {
        return;
    }
    const std::size_t num_variables = sas_task.variables.ranges.size();
    const CausalGraph causal_graph(sas_task);
    std::vector<int> order;
    if (reorder_vars) {
        order = causal_graph.get_ordering();
    } else {
        for (std::size_t var = 0; var != num_variables; ++var) {
            order.push_back(static_cast<int>(var));
        }
    }
    if (filter_unimportant_vars) {
        const std::vector<bool> necessary =
            causal_graph.calculate_important_vars();
        std::println(
            "{} of {} variables necessary.",
            std::ranges::count(necessary, true),
            order.size());
        std::erase_if(order, [&](int var) {
            return !necessary[static_cast<std::size_t>(var)];
        });
    }
    VariableOrder(order, num_variables)
        .apply_to_task(sas_task, filter_unimportant_ops);
}

} // namespace translate
