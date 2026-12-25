#include "translate/translate.h"

#include "translate/fact_groups.h"
#include "translate/instantiate.h"
#include "translate/normalize.h"
#include "translate/options.h"
#include "translate/pddl_to_prolog.h"
#include "translate/simplify.h"
#include "translate/system_exit.h"
#include "translate/timers.h"
#include "translate/translate_to_sas.h"
#include "translate/variable_order.h"

#include "translate/pddl_parser/parse_error.h"
#include "translate/pddl_parser/pddl_file.h"

#include <argparse/argparse.hpp>

#include <exception>
#include <fstream>
#include <iostream>
#include <optional>
#include <print>
#include <tuple>
#include <utility>
#include <vector>

namespace translate {

namespace {

ExitCode report_not_implemented()
{
    std::println(std::cerr, "The C++ translator is not implemented yet.");
    return ExitCode::CRITICAL_ERROR;
}

// Whether the options need parts of the translator that are not ported yet.
bool needs_unported_parts(const Options& options)
{
    return options.give_up_cost || options.budget || options.discount_factor;
}

/*
  Simplifies the task and orders its variables, as pddl_to_sas in
  translate.py after the translation. Returns false if the task was
  replaced by a trivial task, which skips the remaining steps.
*/
bool simplify_task(
    std::optional<SASTask>& sas_task,
    const pddl::Task& task,
    const Options& options)
{
    if (options.filter_unreachable_facts) {
        const Timing timing("Detecting unreachable propositions", true);
        switch (filter_unreachable_propositions(
            *sas_task,
            options.filter_unimportant_ops)) {
        case SimplificationResult::SIMPLIFIED: break;
        case SimplificationResult::IMPOSSIBLE:
            sas_task =
                unsolvable_sas_task("Simplified to trivially false goal", task);
            return false;
        case SimplificationResult::TRIVIALLY_SOLVABLE:
            sas_task = solvable_sas_task("Simplified to empty goal", task);
            return false;
        }
    }

    if (options.reorder_variables || options.filter_unimportant_vars) {
        const Timing timing("Reordering and filtering variables", true);
        find_and_apply_variable_order(
            *sas_task,
            options.reorder_variables,
            options.filter_unimportant_vars,
            options.filter_unimportant_ops);
    }
    return true;
}

int run_translate(const argparse::ArgumentParser& parser)
{
    Options options;
    try {
        options = read_options(parser);
    } catch (const std::exception& e) {
        std::println(std::cerr, "{}", e.what());
        return std::to_underlying(ExitCode::INPUT_ERROR);
    }

    return std::to_underlying(translate(options));
}

} // namespace

ExitCode translate(const Options& options)
{
    const Timer timer;
    try {
        pddl::Task task = [&] {
            const Timing timing("Parsing", true);
            return pddl_parser::open(options.domain, options.task);
        }();
        if (options.dump_pddl_task) {
            task.dump(std::cout);
            return ExitCode::SUCCESS;
        }

        {
            const Timing timing("Normalizing task");
            normalize(task, options.enumerate_forall);
        }
        if (options.generate_relaxed_task) {
            /*
              The Python translator fails for probabilistic actions, which
              have no attribute 'effects'.
            */
            return report_not_implemented();
        }
        if (options.dump_normalized_task) {
            task.dump(std::cout);
            return ExitCode::SUCCESS;
        }

        InstantiatedTask instantiated_task;
        {
            const Timing timing("Instantiating", true);
            if (options.dump_datalog_program) {
                translate_to_prolog(task).dump(std::cout);
                return ExitCode::SUCCESS;
            }
            instantiated_task = explore(task);
        }
        if (options.dump_instantiated_task) {
            instantiated_task.dump(std::cout, task);
            return ExitCode::SUCCESS;
        }

        std::optional<SASTask> sas_task;
        if (!instantiated_task.relaxed_reachable) {
            if (options.dump_fact_groups) {
                std::println("No relaxed solution");
                return ExitCode::SUCCESS;
            }
            sas_task = unsolvable_sas_task("No relaxed solution", task);
        } else {
            FactGroups fact_groups;
            {
                const Timing timing("Computing fact groups", true);
                fact_groups = compute_groups(task, instantiated_task, options);
            }
            if (options.dump_fact_groups) {
                fact_groups.dump(std::cout);
                return ExitCode::SUCCESS;
            }

            sas_task =
                translate_to_sas(task, instantiated_task, fact_groups, options);
            if (simplify_task(sas_task, task, options) &&
                needs_unported_parts(options)) {
                return report_not_implemented();
            }
        }

        dump_statistics(*sas_task);
        {
            const Timing timing("Writing output");
            std::ofstream sas_output_file(options.sas_file);
            std::ofstream mutex_output_file(options.mutex_file);
            sas_task->output(sas_output_file, mutex_output_file);
        }
        std::println("Done! {}", timer.to_string());
    } catch (const pddl_parser::ParseError& e) {
        std::println(std::cerr, "{}", e.what());
        return ExitCode::SYSTEM_EXIT;
    } catch (const SystemExit& e) {
        std::println(std::cerr, "{}", e.what());
        return ExitCode::SYSTEM_EXIT;
    }
    return ExitCode::SUCCESS;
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
        "Translates a PDDL task into a probabilistic SAS task, as the "
        "translator in translate/translate.py.");

    add_options(translate_parser);
}

} // namespace translate
