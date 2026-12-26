#include "translate.h"

#include "translate/common/errors.h"
#include "translate/common/timers.h"
#include "translate/fact_groups.h"
#include "translate/instantiation/instantiate.h"
#include "translate/instantiation/pddl_to_prolog.h"
#include "translate/normalize.h"
#include "translate/options.h"
#include "translate/simplify.h"
#include "translate/translation/translate_to_sas.h"
#include "translate/variable_order.h"

#include "translate/compilations/budget.h"
#include "translate/compilations/discount.h"
#include "translate/compilations/goal_effects.h"

#include "translate/parser/pddl_file.h"

#include <argparse/argparse.hpp>

#include <cstddef>
#include <exception>
#include <format>
#include <fstream>
#include <iostream>
#include <memory>
#include <new>
#include <optional>
#include <print>
#include <tuple>
#include <utility>
#include <vector>

#if defined(__unix__) || defined(__APPLE__)
#include <csignal>
#include <unistd.h>
#endif

namespace translate {

namespace {

// The exit codes of the translator, as in driver/returncodes.py.
enum class ExitCode {
    SUCCESS = 0,
    // For invalid or unsupported input.
    INVALID_INPUT = 1,
    OUT_OF_MEMORY = 20,
    OUT_OF_TIME = 21,
    // If the budget is negative or a budget cost is not an integer.
    INCOMPATIBLE_OPTIONS = 22,
    CRITICAL_ERROR = 30,
    INPUT_ERROR = 31
};

// The memory that is freed when the translator runs out of memory, so that
// it can report it.
constexpr std::size_t EMERGENCY_MEMORY_BYTES = 10'000'000;

#if defined(__unix__) || defined(__APPLE__)
// Ends the translator when it hits the time limit. Only calls functions
// that are safe in a signal handler.
extern "C" void handle_sigxcpu(int)
{
    constexpr char message[] = "\nTranslator hit the time limit\n";
    [[maybe_unused]]
    const auto written = write(STDOUT_FILENO, message, sizeof(message) - 1);
    _exit(std::to_underlying(ExitCode::OUT_OF_TIME));
}
#endif

/*
  Simplifies the task and orders its variables. Returns false if the task was
  replaced by a trivial task, which skips the remaining steps.
*/
bool simplify_task(
    std::optional<SASTask>& sas_task,
    const pddl::Task& task,
    const Options& options)
{
    if (options.filter_unreachable_facts) {
        const common::Timing timing("Detecting unreachable propositions", true);
        switch (filter_unreachable_propositions(
            *sas_task,
            options.filter_unimportant_ops)) {
        case SimplificationResult::SIMPLIFIED: break;
        case SimplificationResult::IMPOSSIBLE:
            sas_task = translation::unsolvable_sas_task(
                "Simplified to trivially false goal",
                task);
            return false;
        case SimplificationResult::TRIVIALLY_SOLVABLE:
            sas_task = translation::solvable_sas_task(
                "Simplified to empty goal",
                task);
            return false;
        }
    }

    if (options.reorder_variables || options.filter_unimportant_vars) {
        const common::Timing timing("Reordering and filtering variables", true);
        find_and_apply_variable_order(
            *sas_task,
            options.reorder_variables,
            options.filter_unimportant_vars,
            options.filter_unimportant_ops);
    }
    return true;
}

/*
  Adds the give-up operator and compiles the budget and the discount factor
  into the task.
*/
void compile_task(SASTask& sas_task, const Options& options)
{
    std::vector<SASEffect> goal_effects;
    if (options.give_up_cost || options.discount_factor) {
        goal_effects = compilations::make_goal_effects(sas_task);
    }

    if (options.give_up_cost) {
        std::vector<SASOutcome> outcomes;
        outcomes.emplace_back(common::Rational(1), goal_effects);
        sas_task.operators.emplace_back(
            "(finite-penalty-give-up)",
            std::vector<FactPair>{},
            std::move(outcomes),
            *options.give_up_cost);
    }

    if (options.budget) {
        const common::Timing timing("Compiling budget", true);
        if (*options.budget < 0) {
            throw common::IncompatibleOptionsError(
                std::format(
                    "Budget must be non-negative! Got {}.",
                    *options.budget));
        }
        compilations::augment_task_by_budget(
            sas_task,
            *options.budget,
            options.budget_cost_type);

        // The budget compilation puts the budget variable first.
        for (SASEffect& effect : goal_effects) {
            ++effect.fact.var;
        }
    }

    if (options.discount_factor) {
        const common::Timing timing("Compiling discount factor", true);
        if (!(common::Rational(0) < *options.discount_factor &&
              *options.discount_factor < common::Rational(1))) {
            throw common::InputError(
                std::format(
                    "The discount factor must be in the range (0, 1)! Got {}.",
                    options.discount_factor->to_string()));
        }
        compilations::augment_task_by_discount_factor(
            sas_task,
            *options.discount_factor,
            goal_effects);
    }
}

// The meaning of the exit code, or nullptr if there is none.
const char* get_exit_code_message(ExitCode exitcode)
{
    switch (exitcode) {
    case ExitCode::SUCCESS: return nullptr;
    case ExitCode::INVALID_INPUT: return "Invalid or unsupported input.";
    case ExitCode::OUT_OF_MEMORY: return "Memory limit has been reached.";
    case ExitCode::OUT_OF_TIME: return "Time limit has been reached.";
    case ExitCode::INCOMPATIBLE_OPTIONS:
        return "The options do not fit the task.";
    case ExitCode::CRITICAL_ERROR: return "Unexplained error occurred.";
    case ExitCode::INPUT_ERROR: return "Usage error occurred.";
    }
    return nullptr;
}

bool is_exit_code_error(ExitCode exitcode)
{
    switch (exitcode) {
    case ExitCode::SUCCESS:
    case ExitCode::OUT_OF_MEMORY:
    case ExitCode::OUT_OF_TIME: return false;
    default: return true;
    }
}

// Prints the meaning of the exit code, to stderr if it is an error.
void report_exit_code(ExitCode exitcode)
{
    if (const char* message = get_exit_code_message(exitcode)) {
        std::println(
            is_exit_code_error(exitcode) ? std::cerr : std::cout,
            "{}",
            message);
    }
}

int run_translate(const argparse::ArgumentParser& parser)
{
#if defined(__unix__) || defined(__APPLE__)
    std::signal(SIGXCPU, handle_sigxcpu);
#endif

    auto emergency_memory = std::make_unique<char[]>(EMERGENCY_MEMORY_BYTES);
    ExitCode exitcode = ExitCode::SUCCESS;

    try {
        try {
            translate(read_options(parser));
        } catch (const std::bad_alloc&) {
            emergency_memory.reset();
            throw;
        } catch (const std::exception& e) {
            std::println("Translator aborted by exception: {}", e.what());
            throw;
        }
    } catch (const std::bad_alloc&) {
        std::println();
        std::println("Translator ran out of memory");
        exitcode = ExitCode::OUT_OF_MEMORY;
    } catch (const common::UsageError&) {
        exitcode = ExitCode::INPUT_ERROR;
    } catch (const common::InputError&) {
        exitcode = ExitCode::INVALID_INPUT;
    } catch (const common::IncompatibleOptionsError&) {
        exitcode = ExitCode::INCOMPATIBLE_OPTIONS;
    } catch (const std::exception&) {
        exitcode = ExitCode::CRITICAL_ERROR;
    }

    report_exit_code(exitcode);
    return std::to_underlying(exitcode);
}

} // namespace

void translate(const Options& options)
{
    const common::Timer timer;
    pddl::Task task = [&] {
        const common::Timing timing("Parsing", true);
        return parser::open(options.domain, options.task);
    }();
    if (options.dump_pddl_task) {
        task.dump(std::cout);
        return;
    }

    {
        const common::Timing timing("Normalizing task");
        normalize(task, options.enumerate_forall);
    }
    if (options.dump_normalized_task) {
        task.dump(std::cout);
        return;
    }

    instantiation::InstantiatedTask instantiated_task;
    {
        const common::Timing timing("Instantiating", true);
        if (options.dump_datalog_program) {
            instantiation::translate_to_prolog(task).dump(std::cout);
            return;
        }
        instantiated_task = instantiation::explore(task);
    }
    if (options.dump_instantiated_task) {
        instantiated_task.dump(std::cout, task);
        return;
    }

    std::optional<SASTask> sas_task;
    if (!instantiated_task.relaxed_reachable) {
        if (options.dump_fact_groups) {
            std::println("No relaxed solution");
            return;
        }
        sas_task =
            translation::unsolvable_sas_task("No relaxed solution", task);
    } else {
        FactGroups fact_groups;
        {
            const common::Timing timing("Computing fact groups", true);
            fact_groups = compute_groups(task, instantiated_task, options);
        }
        if (options.dump_fact_groups) {
            fact_groups.dump(std::cout);
            return;
        }

        sas_task = translation::translate_to_sas(
            task,
            std::move(instantiated_task),
            std::move(fact_groups),
            options);
        if (simplify_task(sas_task, task, options)) {
            compile_task(*sas_task, options);
        }
    }

    translation::dump_statistics(*sas_task);
    {
        const common::Timing timing("Writing output");
        std::ofstream sas_output_file(options.sas_file);
        std::ofstream mutex_output_file(options.mutex_file);
        sas_task->output(sas_output_file, mutex_output_file);
    }
    std::println("Done! {}", timer.to_string());
}

void add_translate_subcommand(argparse::ArgumentParser& arg_parser)
{
    argparse::ArgumentParser& translate_parser = arg_parser.emplace_subparser(
        std::forward_as_tuple(
            "translate",
            "",
            argparse::default_arguments::help),
        run_translate);

    translate_parser.add_description(
        "Translates a PDDL task into a probabilistic SAS task.");

    add_options(translate_parser);
}

} // namespace translate
