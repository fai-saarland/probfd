#include "translate/options.h"

#include "translate/common/errors.h"

#include <argparse/argparse.hpp>

#include <exception>
#include <optional>
#include <string>

namespace translate {

void add_options(argparse::ArgumentParser& parser)
{
    parser.add_argument("domain").help("path to domain pddl file");
    parser.add_argument("task").help("path to task pddl file");
    parser.add_argument("--full-encoding")
        .help(
            "By default we represent facts that occur in multiple mutex "
            "groups only in one variable. Using this parameter adds these "
            "facts to multiple variables. This can make the meaning of the "
            "variables clearer, but increases the number of facts.")
        .flag();
    parser.add_argument("--invariant-generation-max-candidates")
        .help(
            "max number of candidates for invariant generation (default: "
            "100000). Set to 0 to disable invariant generation and obtain only "
            "binary variables. The limit is needed for grounded input files "
            "that would otherwise produce too many candidates.")
        .default_value(100000)
        .scan<'i', int>();
    parser.add_argument("--sas-file")
        .help(
            "path to the probabilistic SAS output file (default: output.psas)")
        .default_value(std::string("output.psas"));
    parser.add_argument("--mutex-file")
        .help("path to the mutex output file (default: output.mutexes)")
        .default_value(std::string("output.mutexes"));
    parser.add_argument("--invariant-generation-max-time")
        .help("max time for invariant generation (default: 300s)")
        .default_value(300)
        .scan<'i', int>();
    parser.add_argument("--add-implied-preconditions")
        .help(
            "infer additional preconditions. This setting can cause a severe "
            "performance penalty due to weaker relevance analysis (see "
            "issue7).")
        .flag();
    parser.add_argument("--keep-unreachable-facts")
        .help("keep facts that can't be reached from the initial state")
        .flag();
    parser.add_argument("--skip-variable-reordering")
        .help(
            "do not reorder variables based on the causal graph. Do not use "
            "this option with the causal graph heuristic!")
        .flag();
    parser.add_argument("--keep-unimportant-variables")
        .help(
            "keep variables that do not influence the goal in the causal "
            "graph")
        .flag();
    parser.add_argument("--drop-unimportant-operators")
        .help("keep operators with empty effect")
        .flag();
    parser.add_argument("--dump-task")
        .help("dump human-readable SAS+ representation of the task")
        .flag();
    parser.add_argument("--dump-pddl-task")
        .help("dump the parsed PDDL task and stop")
        .flag()
        .hidden();
    parser.add_argument("--dump-normalized-task")
        .help("dump the normalized PDDL task and stop")
        .flag()
        .hidden();
    parser.add_argument("--dump-datalog-program")
        .help("dump the Datalog program of the reachability analysis and stop")
        .flag()
        .hidden();
    parser.add_argument("--dump-instantiated-task")
        .help("dump the instantiated task and stop")
        .flag()
        .hidden();
    parser.add_argument("--dump-fact-groups")
        .help("dump the fact groups and stop")
        .flag()
        .hidden();
    parser.add_argument("--enumerate-forall")
        .help("Tries to enumerate forall expression in preconditions")
        .flag();
    parser.add_argument("--force-probabilistic")
        .help(
            "Enforces probabilistic sas output, even if all operators are "
            "deterministic")
        .flag();
    parser.add_argument("--budget")
        .help("Budget compilation with given initial budget")
        .scan<'i', int>();
    parser.add_argument("--budget-cost-type")
        .help("How actions affect the budget")
        .choices("cost", "one", "plus_one", "min_one")
        .default_value(std::string("cost"));
    parser.add_argument("--give-up-cost").metavar("FRACTION");
    parser.add_argument("--discount-factor")
        .help(
            "Discounted SSP compilation with given discount factor in range "
            "(0, 1)")
        .metavar("FRACTION");
}

Options read_options(const argparse::ArgumentParser& parser)
{
    const auto read_rational =
        [&](const std::string& name) -> std::optional<common::Rational> {
        if (const auto text = parser.present<std::string>(name)) {
            try {
                return common::Rational::parse(*text);
            } catch (const std::exception& e) {
                throw common::UsageError(e.what());
            }
        }
        return std::nullopt;
    };

    const std::string cost_type = parser.get<std::string>("--budget-cost-type");

    return Options{
        .domain = parser.get<std::string>("domain"),
        .task = parser.get<std::string>("task"),
        .use_partial_encoding = !parser.get<bool>("--full-encoding"),
        .invariant_generation_max_candidates =
            parser.get<int>("--invariant-generation-max-candidates"),
        .sas_file = parser.get<std::string>("--sas-file"),
        .mutex_file = parser.get<std::string>("--mutex-file"),
        .invariant_generation_max_time =
            parser.get<int>("--invariant-generation-max-time"),
        .add_implied_preconditions =
            parser.get<bool>("--add-implied-preconditions"),
        .filter_unreachable_facts =
            !parser.get<bool>("--keep-unreachable-facts"),
        .reorder_variables = !parser.get<bool>("--skip-variable-reordering"),
        .filter_unimportant_vars =
            !parser.get<bool>("--keep-unimportant-variables"),
        .filter_unimportant_ops =
            parser.get<bool>("--drop-unimportant-operators"),
        .dump_task = parser.get<bool>("--dump-task"),
        .enumerate_forall = parser.get<bool>("--enumerate-forall"),
        .force_probabilistic = parser.get<bool>("--force-probabilistic"),
        .budget = parser.present<int>("--budget"),
        .budget_cost_type = cost_type == "one"        ? BudgetCostType::ONE
                            : cost_type == "plus_one" ? BudgetCostType::PLUS_ONE
                            : cost_type == "min_one"  ? BudgetCostType::MIN_ONE
                                                      : BudgetCostType::COST,
        .give_up_cost = read_rational("--give-up-cost"),
        .discount_factor = read_rational("--discount-factor"),
        .dump_pddl_task = parser.get<bool>("--dump-pddl-task"),
        .dump_normalized_task = parser.get<bool>("--dump-normalized-task"),
        .dump_datalog_program = parser.get<bool>("--dump-datalog-program"),
        .dump_instantiated_task = parser.get<bool>("--dump-instantiated-task"),
        .dump_fact_groups = parser.get<bool>("--dump-fact-groups")};
}

} // namespace translate
