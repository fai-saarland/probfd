#include "probfd/cartesian_abstractions/trace_based_flaw_generator.h"

#include "probfd/cartesian_abstractions/abstract_state.h"
#include "probfd/cartesian_abstractions/astar_trace_generator.h"
#include "probfd/cartesian_abstractions/cartesian_abstraction.h"
#include "probfd/cartesian_abstractions/trace_generator.h"
#include "probfd/cartesian_abstractions/utils.h"

#include "probfd/utils/guards.h"

#include "probfd/probabilistic_operator_space.h"
#include "probfd/probabilistic_task.h"

#include "downward/task_utils/task_properties.h"

#include "downward/utils/countdown_timer.h"
#include "downward/utils/log_proxy.h"
#include "downward/utils/memory.h"

#include "downward/axioms.h"
#include "downward/cartesian_set.h"
#include "downward/initial_state_values.h"
#include "downward/state.h"

#include <cassert>
#include <deque>
#include <ostream>
#include <utility>

using namespace std;
using namespace downward;

namespace probfd::cartesian_abstractions {

TraceBasedFlawGenerator::TraceBasedFlawGenerator(
    TraceGenerator* trace_generator)
    : trace_generator_(trace_generator)
{
}

TraceBasedFlawGenerator::~TraceBasedFlawGenerator() = default;

std::unique_ptr<Trace> TraceBasedFlawGenerator::find_trace(
    CartesianAbstraction& abstraction,
    int init_id,
    CartesianHeuristic& heuristic,
    utils::CountdownTimer& timer)
{
    TimerScope scope(find_trace_timer_);
    return trace_generator_->find_trace(abstraction, init_id, heuristic, timer);
}

optional<Flaw> TraceBasedFlawGenerator::generate_flaw(
    const ProbabilisticTaskTuple& task,
    const std::vector<int>& domain_sizes,
    CartesianAbstraction& abstraction,
    const AbstractState* initial_state,
    CartesianHeuristic& heuristic,
    utils::LogProxy& log,
    utils::CountdownTimer& timer)
{
    const std::unique_ptr<Trace> solution =
        find_trace(abstraction, initial_state->get_id(), heuristic, timer);

    if (!solution) {
        if (log.is_at_least_normal()) {
            log.println("Abstract task is unsolvable.");
        }

        return std::nullopt;
    }

    optional<Flaw> flaw =
        find_flaw(task, domain_sizes, *solution, abstraction, log, timer);

    if (!flaw && log.is_at_least_normal()) {
        log.println("Found a plan without a flaw in the determinized problem.");
    }

    return flaw;
}

optional<Flaw> TraceBasedFlawGenerator::find_flaw(
    const ProbabilisticTaskTuple& task,
    const std::vector<int>& domain_sizes,
    const Trace& solution,
    const CartesianAbstraction& abstraction,
    utils::LogProxy& log,
    const utils::CountdownTimer& timer)
{
    TimerScope scope(find_flaw_timer_);

    const auto& variables = get_variables(task);
    const auto& axioms = get_axioms(task);
    const auto& operators = get_operators(task);
    const auto& goals = get_goal(task);
    const auto& init_vals = get_init(task);

    State concrete_state = init_vals.get_initial_state();

    AxiomEvaluator& axiom_evaluator = g_axiom_evaluators[variables, axioms];

    if (log.is_at_least_debug()) log.println("Check solution:");

    const AbstractState* abstract_state = &abstraction.get_initial_state();

    assert(abstract_state->get_cartesian_set().contains(concrete_state));

    if (log.is_at_least_debug())
        log.println("  Initial abstract state: {}", *abstract_state);

    for (const auto& [op_id, eff_id, target_id] : solution) {
        timer.throw_if_expired();
        if (!utils::extra_memory_padding_is_reserved()) break;
        ProbabilisticOperatorProxy op = operators[op_id];

        if (!task_properties::is_applicable(op, concrete_state)) {
            if (log.is_at_least_debug())
                log.println("  Operator not applicable: {}", op.get_name());

            return Flaw(
                std::move(concrete_state),
                *abstract_state,
                get_cartesian_set(domain_sizes, op.get_preconditions()));
        }

        const AbstractState* next_abstract_state =
            &abstraction.get_abstract_state(target_id);
        const CartesianSet& next_cartesian_set =
            next_abstract_state->get_cartesian_set();

        if (log.is_at_least_debug())
            log.println(
                "  Move to {} with {}",
                next_cartesian_set,
                op.get_name());

        const auto outcome = op.get_outcomes()[eff_id];
        State next_concrete_state =
            concrete_state.get_unregistered_successor(axiom_evaluator, outcome);

        if (!next_cartesian_set.contains(next_concrete_state)) {
            if (log.is_at_least_debug()) log.println("  Paths deviate.");
            return Flaw(
                std::move(concrete_state),
                *abstract_state,
                regress(next_cartesian_set, op, outcome.get_effects()));
        }

        abstract_state = next_abstract_state;
        concrete_state = std::move(next_concrete_state);
    }

    assert(abstraction.get_goals().contains(abstract_state->get_id()));
    if (task_properties::is_goal_state(goals, concrete_state)) {
        // We found a concrete solution.
        return std::nullopt;
    }

    if (log.is_at_least_debug()) log.println("  Goal test failed.");
    return Flaw(
        std::move(concrete_state),
        *abstract_state,
        get_cartesian_set(domain_sizes, goals));
}

void TraceBasedFlawGenerator::notify_split()
{
    trace_generator_->notify_split();
}

void TraceBasedFlawGenerator::print_statistics(utils::LogProxy& log)
{
    if (log.is_at_least_normal()) {
        log.println(
            "Time for finding abstract traces: {}",
            find_trace_timer_());
        log.println("Time for finding trace flaws: {}", find_flaw_timer_());
    }
}

std::unique_ptr<FlawGenerator>
AStarFlawGeneratorFactory::create_flaw_generator()
{
    return std::make_unique<TraceBasedFlawGenerator>(new AStarTraceGenerator());
}

} // namespace probfd::cartesian_abstractions
