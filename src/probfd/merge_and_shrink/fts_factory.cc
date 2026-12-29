#include "probfd/merge_and_shrink/fts_factory.h"

#include "probfd/merge_and_shrink/distances.h"
#include "probfd/merge_and_shrink/factored_mapping.h"
#include "probfd/merge_and_shrink/factored_transition_system.h"
#include "probfd/merge_and_shrink/labels.h"
#include "probfd/merge_and_shrink/transition_system.h"

#include "probfd/task_utils/task_properties.h"

#include "probfd/probabilistic_task.h"
#include "probfd/termination_costs.h"
#include "probfd/value_type.h"

#include "downward/task_utils/task_properties.h"

#include "downward/utils/collections.h"
#include "downward/utils/log_proxy.h"

#include "downward/goal_fact_list.h"
#include "downward/initial_state_values.h"
#include "probfd/probabilistic_operator_space.h"

#include <cassert>
#include <map>
#include <ranges>
#include <vector>

using namespace std;
using namespace downward;

namespace probfd::merge_and_shrink {

namespace {

struct FactorData {
    struct LabelGroupCost {
        LabelGroup label_group;
        value_t cost = INFINITE_VALUE;
    };

    // The following two attributes are only used for statistics
    vector<int> incorporated_variables;

    vector<int> label_to_local_label;
    vector<LocalLabelInfo> local_label_infos;
    std::map<std::vector<value_t>, LabelGroupCost> irrelevant_labels;

    dynamic_bitset::DynamicBitset<uint64_t> goal_states;
    int init_state;

    explicit FactorData(int num_local_states)
        : goal_states(
              dynamic_bitset::DynamicBitset<uint64_t>::uninitialized(
                  num_local_states))
    {
    }

    FactorData(FactorData&& other) = default;

    FactorData(const FactorData& other) = delete;
    FactorData& operator=(const FactorData& other) = delete;
    FactorData& operator=(FactorData&& other) = delete;
};

void initialize_transition_system_data(
    const ProbabilisticTaskTuple& task,
    int max_num_labels,
    vector<FactorData>& transition_system_data_by_var)
{
    const auto& variables = get_variables(task);
    const auto& goals = get_goal(task);
    const auto& init_vals = get_init(task);

    const State initial_state = init_vals.get_initial_state();

    auto goals_it = std::ranges::begin(goals);
    const auto goals_end = std::ranges::end(goals);

    transition_system_data_by_var.reserve(variables.size());

    for (VariableProxy var : variables) {
        const int var_id = var.get_id();
        const int num_local_states = var.get_domain_size();

        FactorData& ts_data =
            transition_system_data_by_var.emplace_back(num_local_states);
        ts_data.incorporated_variables.push_back(var_id);
        ts_data.label_to_local_label.resize(max_num_labels, -1);
        ts_data.init_state = initial_state[var_id];

        if (goals_it != goals_end && (*goals_it).var == var_id) {
            ts_data.goal_states.reset();
            ts_data.goal_states[(*goals_it).value] = true;
            ++goals_it;
        } else {
            ts_data.goal_states.set();
        }
    }
}

void build_transitions_for_operator(
    ProbabilisticOperatorProxy op,
    const VariableSpace& variables,
    const OperatorCostFunction<value_t>& cost_function,
    vector<FactorData>& transition_system_data_by_var)
{
    const int label = op.get_id();
    const value_t label_cost = cost_function.get_operator_cost(op.get_id());

    const auto preconditions = op.get_preconditions();
    const auto outcomes = op.get_outcomes();

    const int num_outcomes = static_cast<int>(outcomes.size());

    auto precondition_it = std::ranges::begin(preconditions);
    const auto precondition_end = std::ranges::end(preconditions);
    std::vector<std::pair<int, int>> outcome_effects_it;

    for (auto outcome : outcomes) {
        outcome_effects_it.emplace_back(0, outcome.get_effects().size());
    }

    auto on_no_precondition = [&](int var_id) {
        vector<Transition> var_transitions;
        const int range = variables[var_id].get_domain_size();
        var_transitions.reserve(range);

        // Has no precondition on this variable
        for (int src : std::views::iota(0, range)) {
            var_transitions.emplace_back(src, std::vector(num_outcomes, -1));
        }

        for (int e = 0; e != num_outcomes; ++e) {
            auto outcome_effects = outcomes[e].get_effects();
            if (auto& [eff_id, num_effs] = outcome_effects_it[e];
                eff_id != num_effs &&
                outcome_effects[eff_id].get_fact().var == var_id) {
                // Has an effect on this variable
                for (const int src : std::views::iota(0, range)) {
                    var_transitions[src].targets[e] =
                        outcome_effects[eff_id].get_fact().value;
                }
                ++eff_id;
            } else {
                // Has no effect on this variable
                for (const int src : std::views::iota(0, range)) {
                    var_transitions[src].targets[e] = src;
                }
            }
        }

        assert(utils::is_sorted_unique(var_transitions));

        transition_system_data_by_var[var_id].local_label_infos.emplace_back(
            LabelGroup{label},
            std::move(var_transitions),
            label_cost);
    };

    int var_id = 0;
    for (; precondition_it != precondition_end; ++precondition_it, ++var_id) {
        const auto [pre_var, pre_val] = *precondition_it;
        for (; pre_var != var_id; ++var_id) {
            on_no_precondition(var_id);
        }

        // Has a precondition on this variable
        vector<Transition> var_transitions;
        auto& [src, targets] = var_transitions.emplace_back(
            pre_val,
            std::vector<int>(num_outcomes));

        for (int e = 0; e != num_outcomes; ++e) {
            auto outcome_effects = outcomes[e].get_effects();
            if (auto& [eff_id, num_effs] = outcome_effects_it[e];
                eff_id != num_effs &&
                outcome_effects[eff_id].get_fact().var == var_id) {
                // Has an effect on this variable
                targets[e] = outcome_effects[eff_id].get_fact().value;
                ++eff_id;
            } else {
                // Has no effect on this variable
                targets[e] = pre_val;
            }
        }

        auto& data = transition_system_data_by_var[var_id];

        assert(utils::is_sorted_unique(var_transitions));

        data.local_label_infos.emplace_back(
            LabelGroup{label},
            std::move(var_transitions),
            label_cost);
    }

    for (; std::cmp_not_equal(var_id, variables.size()); ++var_id) {
        on_no_precondition(var_id);
    }
}

void build_transitions(
    const ProbabilisticTaskTuple& task,
    const Labels& labels,
    vector<FactorData>& transition_system_data_by_var)
{
    const auto& variables = get_variables(task);
    const auto& operators = get_operators(task);
    const auto& cost_function = get<OperatorCostFunction<value_t>&>(task);

    /*
      - Compute all transitions of all operators for all variables, grouping
        transitions of locally equivalent labels for a given variable.
      - Computes relevant operator information as a side effect.
    */
    for (const ProbabilisticOperatorProxy op : operators) {
        build_transitions_for_operator(
            op,
            variables,
            cost_function,
            transition_system_data_by_var);
    }

    /*
      Merge labels with equivalent transitions into the same labels group.
    */
    for (FactorData& ts_data : transition_system_data_by_var) {
        auto& local_label_infos = ts_data.local_label_infos;

        // Merge equivalent label groups
        auto cmp = [&](const LocalLabelInfo* left,
                       const LocalLabelInfo* right) {
            return std::tie(
                       left->get_probabilities(labels),
                       left->get_transitions()) <=>
                       std::tie(
                           right->get_probabilities(labels),
                           right->get_transitions()) <
                   0;
        };

        std::set<LocalLabelInfo*, decltype(cmp)> duplicates(cmp);

        for (LocalLabelInfo& element : local_label_infos) {
            auto [it, inserted] = duplicates.insert(&element);
            if (inserted) continue;

            LocalLabelInfo& first_occurence = **it;
            first_occurence.merge(element);
        }

        std::erase_if(local_label_infos, [&](const LocalLabelInfo& element) {
            return element.get_label_group().empty();
        });

        // Construct global label to local label mapping
        for (const auto& [index, local_label_info] :
             std::views::enumerate(local_label_infos)) {
            for (const int label : local_label_info.get_label_group()) {
                ts_data.label_to_local_label[label] = index;
            }
        }
    }
}

} // namespace

FactoredTransitionSystem create_factored_transition_system(
    const ProbabilisticTaskTuple& task,
    utils::LogProxy& log)
{
    const auto& variables = get_variables(task);
    const auto& axioms = get_axioms(task);
    const auto& operators = get_operators(task);

    downward::task_properties::verify_no_axioms(axioms);
    task_properties::verify_no_conditional_effects(operators);

    if (log.is_at_least_normal()) {
        log.println("Building atomic transition systems... ");
    }

    const auto& cost_function = get<OperatorCostFunction<value_t>&>(task);

    Labels labels(operators, cost_function);

    vector<FactorData> transition_system_data_by_var;

    initialize_transition_system_data(
        task,
        labels.get_max_num_labels(),
        transition_system_data_by_var);

    build_transitions(task, labels, transition_system_data_by_var);

    const int num_variables = static_cast<int>(variables.size());
    assert(num_variables >= 1);

    // Create the actual Factor objects.
    vector<Factor> factors;

    // We reserve space for the data structures systems added later by merging.
    factors.reserve(num_variables * 2 - 1);

    for (const VariableProxy& var : variables) {
        auto& ts_data = transition_system_data_by_var[var.get_id()];
        auto&& [ts, fm, distances] = factors.emplace_back();
        ts = std::make_unique<TransitionSystem>(
            std::move(ts_data.incorporated_variables),
            std::move(ts_data.label_to_local_label),
            std::move(ts_data.local_label_infos),
            ts_data.init_state,
            std::move(ts_data.goal_states));
        fm = std::make_unique<FactoredMappingAtomic>(
            var.get_domain_size(),
            var.get_id());
        distances = std::make_unique<Distances>();
    }

    const TerminationCosts& termination_costs = get_termination_costs(task);

    return FactoredTransitionSystem(
        std::move(labels),
        std::move(factors),
        {.non_goal_termination_cost =
             termination_costs.get_non_goal_termination_cost(),
         .goal_termination_cost =
             termination_costs.get_goal_termination_cost()});
}

} // namespace probfd::merge_and_shrink