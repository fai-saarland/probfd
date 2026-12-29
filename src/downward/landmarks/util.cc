#include "downward/landmarks/util.h"

#include "downward/landmarks/landmark.h"
#include "downward/landmarks/landmark_graph.h"

#include "downward/abstract_task.h"
#include "downward/axiom_utils.h"
#include "downward/state.h"
#include "downward/utils/log_proxy.h"

#include <limits>

using namespace std;

namespace downward::landmarks {
static bool _possibly_fires(
    const EffectConditionsProxy& conditions,
    const vector<vector<bool>>& reached)
{
    for (const auto [var, value] : conditions)
        if (!reached[var][value]) return false;
    return true;
}

unordered_map<int, int>
_intersect(const unordered_map<int, int>& a, const unordered_map<int, int>& b)
{
    if (a.size() > b.size()) return _intersect(b, a);
    unordered_map<int, int> result;
    for (const auto& pair_a : a) {
        const auto it_b = b.find(pair_a.first);
        if (it_b != b.end() && it_b->second == pair_a.second)
            result.insert(pair_a);
    }
    return result;
}

bool possibly_reaches_lm(
    const AxiomOrOperatorProxy& op,
    const vector<vector<bool>>& reached,
    const Landmark& landmark)
{
    /* Check whether operator o can possibly make landmark lmp true in a
       relaxed task (as given by the reachability information in reached) */

    assert(!reached.empty());

    // Test whether all preconditions of o can be reached
    // Otherwise, operator is not applicable
    PreconditionsProxy preconditions = op.get_preconditions();
    for (const auto [var, value] : preconditions)
        if (!reached[var][value]) return false;

    // Go through all effects of o and check whether one can reach a
    // proposition in lmp
    for (EffectProxy effect : op.get_effects()) {
        FactPair effect_fact = effect.get_fact();
        assert(!reached[effect_fact.var].empty());
        for (const FactPair& fact : landmark.facts) {
            if (effect_fact == fact) {
                if (_possibly_fires(effect.get_conditions(), reached))
                    return true;
                break;
            }
        }
    }

    return false;
}

AxiomOrOperatorProxy get_operator_or_axiom(
    const AxiomSpace& axioms,
    const ClassicalOperatorSpace& operators,
    int op_or_axiom_id)
{
    if (op_or_axiom_id < 0) {
        return axioms[-op_or_axiom_id - 1];
    } else {
        return operators[op_or_axiom_id];
    }
}

int get_operator_or_axiom_id(const AxiomOrOperatorProxy& op)
{
    if (op.is_axiom()) {
        return -op.get_id() - 1;
    } else {
        return op.get_id();
    }
}

/*
  The below functions use cout on purpose for dumping a landmark graph.
  TODO: ideally, this should be written to a file or through a logger
  at least, but without the time and memory stamps.
*/
static void dump_node(
    const VariableSpace& variables,
    const State& initial_state,
    const LandmarkNode& node,
    utils::LogProxy& log)
{
    if (log.is_at_least_debug()) {
        cout << "  lm" << node.get_id() << " [label=\"";
        bool first = true;
        const Landmark& landmark = node.get_landmark();
        for (const FactPair fact : landmark.facts) {
            if (!first) {
                if (landmark.disjunctive) {
                    cout << " | ";
                } else if (landmark.conjunctive) {
                    cout << " & ";
                }
            }
            first = false;
            VariableProxy var = variables[fact.var];
            cout << var.get_fact(fact.value).get_name();
        }
        cout << "\"";
        if (landmark.is_true_in_state(initial_state)) {
            cout << ", style=bold";
        }
        if (landmark.is_true_in_goal) { cout << ", style=filled"; }
        cout << "];\n";
    }
}

static void dump_edge(int from, int to, EdgeType edge, utils::LogProxy& log)
{
    if (log.is_at_least_debug()) {
        cout << "      lm" << from << " -> lm" << to << " [label=";
        switch (edge) {
        case EdgeType::NECESSARY: cout << "\"nec\""; break;
        case EdgeType::GREEDY_NECESSARY: cout << "\"gn\""; break;
        case EdgeType::NATURAL: cout << "\"n\""; break;
        case EdgeType::REASONABLE: cout << "\"r\", style=dashed"; break;
        }
        cout << "];\n";
    }
}

void dump_landmark_graph(
    const VariableSpace& variables,
    const State& initial_state,
    const LandmarkGraph& graph,
    utils::LogProxy& log)
{
    if (log.is_at_least_debug()) {
        log << "Dumping landmark graph: " << endl;

        cout << "digraph G {\n";
        for (const unique_ptr<LandmarkNode>& node : graph.get_nodes()) {
            dump_node(variables, initial_state, *node, log);
            for (const auto& child : node->children) {
                const LandmarkNode* child_node = child.first;
                const EdgeType& edge = child.second;
                dump_edge(node->get_id(), child_node->get_id(), edge, log);
            }
        }
        cout << "}" << endl;
        log << "Landmark graph end." << endl;
    }
}
} // namespace downward::landmarks
