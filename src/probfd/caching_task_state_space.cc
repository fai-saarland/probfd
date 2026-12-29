#include "probfd/caching_task_state_space.h"

#include "probfd/labelled_successor_pmf.h"

#include "probfd/pmf.h"
#include "probfd/probabilistic_task.h"

#include "downward/utils/log_proxy.h"

#include "downward/evaluator.h"
#include "downward/operator_id.h"
#include "downward/state.h"
#include "probfd/probabilistic_operator_space.h"

#include <cassert>
#include <functional>
#include <ostream>
#include <ranges>
#include <span>
#include <type_traits>

using namespace std::ranges;
using namespace std::views;

using namespace downward;

namespace probfd {

CachingTaskStateSpace::CachingTaskStateSpace(
    const VariableSpace& variables,
    const AxiomSpace& axioms,
    std::shared_ptr<ProbabilisticOperatorSpace> operators,
    const InitialStateValues& initial_values,
    std::vector<std::shared_ptr<Evaluator>> path_dependent_evaluators)
    : TaskStateSpace(
          variables,
          axioms,
          std::move(operators),
          initial_values,
          std::move(path_dependent_evaluators))
{
}

void CachingTaskStateSpace::generate_applicable_actions(
    const State& state,
    std::vector<OperatorID>& result)
{
    const CacheEntry& entry = lookup(state);
    result.reserve(entry.naops);
    for (size_t i = 0; i != entry.naops; ++i) {
        result.push_back(entry.aops[i]);
    }

    ++statistics_.aops_generator_calls;
    statistics_.generated_operators += result.size();
}

void CachingTaskStateSpace::generate_action_transitions(
    const State& state,
    OperatorID operator_id,
    SuccessorPMF& successor_pmf)
{
    const CacheEntry& entry = lookup(state);
    assert(entry.is_initialized());
    const StateID* succs = entry.succs;

    const auto it =
        find_if(counted(entry.aops, entry.naops), [&](OperatorID id) {
            if (operator_id == id) return true;
            succs += (*operators_)[id].get_outcomes().size();
            return false;
        });

    successor_pmf.non_source_probability = 0_vt;

    for (const auto out = (*operators_)[*it];
         const auto outcome : out.get_outcomes()) {
        const auto succ = *succs++;
        if (state.get_id() == succ) continue;
        successor_pmf.add_non_source_probability(
            succ,
            outcome.get_probability());
    }

    ++statistics_.single_transition_generator_calls;
}

void CachingTaskStateSpace::generate_all_transitions(
    const State& state,
    std::vector<OperatorID>& aops,
    std::vector<SuccessorPMF>& successor_pmfs)
{
    const auto& [naops, cached_aops, cached_succs] = lookup(state);
    const StateID* succs = cached_succs;
    aops.reserve(naops);
    successor_pmfs.reserve(naops);

    for (OperatorID op_id : counted(cached_aops, naops)) {
        aops.push_back(op_id);

        SuccessorPMF& successor_pmf = successor_pmfs.emplace_back();

        const ProbabilisticOperatorProxy op = (*operators_)[op_id];

        for (const auto outcome : op.get_outcomes()) {
            const auto succ = *succs++;
            if (state.get_id() == succ) continue;
            successor_pmf.add_non_source_probability(
                succ,
                outcome.get_probability());
        }
    }

    ++statistics_.all_transitions_generator_calls;
    statistics_.generated_operators += aops.size();
}

void CachingTaskStateSpace::generate_all_transitions(
    const State& state,
    std::vector<LPMFType>& transitions)
{
    const auto& [naops, cached_aops, cached_succs] = lookup(state);
    const StateID* succs = cached_succs;
    transitions.reserve(naops);

    for (OperatorID op_id : counted(cached_aops, naops)) {
        auto& successor_pmf = transitions.emplace_back(op_id).successor_pmf;

        const ProbabilisticOperatorProxy op = (*operators_)[op_id];
        const ProbabilisticOutcomesProxy outcomes = op.get_outcomes();
        const size_t num_outcomes = outcomes.size();

        for (const auto outcome : outcomes) {
            const auto succ = *succs++;
            if (state.get_id() == succ) continue;
            successor_pmf.add_non_source_probability(
                succ,
                outcome.get_probability());
        }

        statistics_.generated_states += num_outcomes;
    }

    ++statistics_.all_transitions_generator_calls;
    statistics_.generated_operators += transitions.size();
}

void CachingTaskStateSpace::print_statistics(std::ostream& out) const
{
    TaskStateSpace::print_statistics(out);
    println(out, "  Stored arrays in bytes: {}", cache_data_.size_in_bytes());
}

void CachingTaskStateSpace::compute_successor_states(
    const State& state,
    OperatorID op_id,
    std::vector<StateID>& successors)
{
    const ProbabilisticOperatorProxy op = (*operators_)[op_id];
    const auto outcomes = op.get_outcomes();
    const size_t num_outcomes = outcomes.size();
    successors.reserve(num_outcomes);

    for (const ProbabilisticOutcomeProxy outcome : outcomes) {
        State succ =
            state_registry_.get_successor_state(state, outcome.get_effects());

        for (const auto& h : notify_) {
            const OperatorID det_op_id(outcome.get_determinization_id());
            h->notify_state_transition(state, det_op_id, succ);
        }

        successors.emplace_back(succ.get_id());
    }

    ++statistics_.transition_computations;
    statistics_.computed_successors += num_outcomes;
}

void CachingTaskStateSpace::setup_cache(const State& state, CacheEntry& entry)
{
    if (entry.is_initialized()) return;

    assert(aops_.empty() && successors_.empty());
    compute_applicable_operators(state, aops_);
    entry.naops = aops_.size();

    if (entry.naops > 0) {
        entry.aops = cache_data_.allocate<OperatorID>(aops_.size());

        std::vector<StateID> succs;
        for (size_t i = 0; i < aops_.size(); ++i) {
            const OperatorID op = aops_[i];
            entry.aops[i] = op;

            compute_successor_states(state, op, succs);

            for (const StateID s : succs) {
                successors_.push_back(s);
            }

            succs.clear();
        }

        entry.succs = cache_data_.allocate<StateID>(successors_.size());

        for (size_t i = 0; i != successors_.size(); ++i) {
            entry.succs[i] = successors_[i];
        }

        aops_.clear();
        successors_.clear();
    }
}

CachingTaskStateSpace::CacheEntry&
CachingTaskStateSpace::lookup(const State& state)
{
    CacheEntry& entry = cache_[state];
    setup_cache(state, entry);
    return entry;
}

} // namespace probfd
