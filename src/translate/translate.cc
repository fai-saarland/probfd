#include "translate/translate.h"

#include "translate/fact_groups.h"
#include "translate/instantiate.h"
#include "translate/normalize.h"
#include "translate/options.h"
#include "translate/pddl_to_prolog.h"
#include "translate/system_exit.h"
#include "translate/timers.h"

#include "translate/pddl_parser/parse_error.h"
#include "translate/pddl_parser/pddl_file.h"

#include <argparse/argparse.hpp>

#include <exception>
#include <iostream>
#include <print>
#include <tuple>
#include <utility>
#include <vector>

namespace translate {

namespace {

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

        if (!instantiated_task.relaxed_reachable) {
            if (options.dump_fact_groups) {
                std::println("No relaxed solution");
                return ExitCode::SUCCESS;
            }
            std::println(
                std::cerr,
                "The C++ translator is not implemented yet.");
            return ExitCode::CRITICAL_ERROR;
        }

        FactGroups fact_groups;
        {
            const Timing timing("Computing fact groups", true);
            fact_groups = compute_groups(task, instantiated_task, options);
        }
        if (options.dump_fact_groups) {
            fact_groups.dump(std::cout);
            return ExitCode::SUCCESS;
        }
    } catch (const pddl_parser::ParseError& e) {
        std::println(std::cerr, "{}", e.what());
        return ExitCode::SYSTEM_EXIT;
    } catch (const SystemExit& e) {
        std::println(std::cerr, "{}", e.what());
        return ExitCode::SYSTEM_EXIT;
    }

    std::println(std::cerr, "The C++ translator is not implemented yet.");
    return ExitCode::CRITICAL_ERROR;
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
