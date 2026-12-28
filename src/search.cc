#include "search.h"

#include "register_definitions.h"

#include "language/ast/ast_pretty_printer.h"
#include "language/ast/expressions.h"
#include "language/semantics/declaration.h"
#include "language/semantics/decorated_expressions.h"
#include "language/semantics/expression_decorator.h"

#include "language/bytecode/emitter.h"
#include "language/bytecode/program.h"
#include "language/bytecode/virtual_machine.h"

#include "language/parser/lexical_analyzer.h"
#include "language/parser/syntax_analyzer.h"

#include "language/plugins/raw_registry.h"

#include "language/context.h"
#include "language/keywords.h"
#include "language/token_stream.h"

#include "probfd/tasks/root_task.h"

#include "probfd/json/json.h"

#include "probfd/utils/guards.h"
#include "probfd/utils/timed.h"

#include "probfd/probabilistic_operator_space.h"
#include "probfd/probabilistic_task.h"
#include "probfd/solver_interface.h"
#include "probfd/termination_costs.h"

#include "downward/utils/exceptions.h"
#include "downward/utils/logging.h"
#include "downward/utils/strings.h"
#include "downward/utils/system.h"

#include "downward/axiom_space.h"
#include "downward/goal_fact_list.h"
#include "downward/initial_state_values.h"
#include "downward/operator_cost_function.h"
#include "downward/variable_space.h"

#include <charconv>
#include <filesystem>
#include <iostream>
#include <limits>
#include <print>
#include <ranges>
#include <stdexcept>
#include <typeindex>
#include <typeinfo>
#include <vector>

#include <argparse/argparse.hpp>

using namespace std;
using namespace downward::utils;
using namespace language::ast;
using namespace language::parser;
using namespace language::plugins;
using namespace language::semantics;

using downward::utils::ExitCode;

namespace probfd {

template <std::ranges::input_range R>
    requires std::convertible_to<
        std::ranges::range_value_t<R>,
        std::pair<std::string, std::string>>
static std::unique_ptr<Expression>
construct_let(std::unique_ptr<Expression> parsed, R&& predefinitions)
{
    if (std::ranges::empty(predefinitions)) return parsed;

    std::vector<std::pair<std::string, std::unique_ptr<Expression>>>
        variable_definitions;

    variable_definitions.reserve(predefinitions.size());

    for (const auto& [key, definition] : predefinitions) {
        variable_definitions.emplace_back(key, tokenize_and_parse(definition));
    }

    return std::make_unique<LetExpression>(
        std::move(variable_definitions),
        std::move(parsed));
}

static std::unique_ptr<Expression> insert_definitions(
    std::unique_ptr<Expression> parsed,
    const std::string& definitions_file)
{
    std::ifstream fs(definitions_file);
    try {
        auto defs =
            json::read<std::vector<std::pair<std::string, std::string>>>(fs);
        parsed = construct_let(std::move(parsed), defs);
    } catch (std::invalid_argument& e) {
        throw InputError(
            "Could not read definitions from {}:\n{}",
            definitions_file,
            e.what());
    }

    return parsed;
}

static shared_ptr<TaskSolverFactory>
construct_solver(const DecoratedExpression& decorated)
{
    const language::bytecode::Program program =
        language::bytecode::compile(decorated);

    if (const std::type_index type = program.result.operations->type;
        type != typeid(shared_ptr<TaskSolverFactory>)) {
        throw InputError(
            "Expression is of type {}, not TaskSolverFactory.",
            type.name());
    }

    return language::bytecode::execute<shared_ptr<TaskSolverFactory>>(program);
}

static auto construct_solver(const argparse::ArgumentParser& parser)
{
    // Signal handler setup
    register_event_handlers();

    // Parse search string
    std::unique_ptr<Expression> parsed =
        tokenize_and_parse(parser.get("algorithm"));

    // Insert user-defined pre-definitions, if given
    if (const auto definitions_file = parser.present("--definitions-file")) {
        parsed = insert_definitions(std::move(parsed), *definitions_file);
    }

    // Make the features and enums of the namespace probfd available without
    // qualifiers, also in the definitions.
    if (parser.get<bool>("--using-namespace-probfd")) {
        parsed = std::make_unique<UsingExpression>(
            vector<vector<string>>{{"probfd"}},
            std::move(parsed));
    }

    // Print the expression with the definitions and the using-expression.
    std::println(std::cout, "Constructing solver from feature expression:");
    AstPrettyPrinter(std::cout, 4)(*parsed);
    // End the line and separate the outputs by an empty line.
    std::print(std::cout, "\n\n");

    // Register internal pre-definitions
    RawRegistry raw_registry;
    register_definitions(raw_registry);

    // Type check
    std::unique_ptr<DecoratedExpression> decorated =
        decorate(*parsed, raw_registry);

    // std::println(std::cout, "Decorated expression AST:");
    // decorated->print(std::cout, 4);
    // std::print(std::cout, "\n\n");

    // Remove unused definitions if enabled
    if (parser.get<bool>("--ignore-unused-definitions")) {
        const auto defs = decorated->prune_unused_definitions();
        decorated = compress(std::move(decorated));

        if (!defs.empty()) {
            std::println(
                std::cout,
                "Removed unused variables from feature expression: {}",
                defs | views::transform(&VariableDefinition::identifier));
        }

        std::println(std::cout, "Optimized decorated expression AST:");
    } else {
        std::println(std::cout, "Decorated expression AST:");
    }

    decorated->print(std::cout, 4);
    std::print(std::cout, "\n\n");

    // Construct solver factory.
    const auto solver_factory = construct_solver(*decorated);

    // Read the input task.
    std::print(std::cout, "Reading input task... ");
    const SharedProbabilisticTask input_task = run_log_time(
        std::cout,
        probfd::tasks::read_sas_task_from_file,
        parser.get("problem_file"));

    // Create the solver from the input task and return it.
    return solver_factory->create(input_task);
}

static int search(const argparse::ArgumentParser& parser)
{
    ExitCode exitcode;

    try {
        try {
            const auto solver = construct_solver(parser);
            const bool found_solution = run_log_when_done(
                std::cout,
                "Search time: {:.3f}s\n",
                &SolverInterface::solve,
                solver,
                static_cast<FSeconds>(parser.get<double>("--max-search-time")));

            solver->print_statistics();

            exitcode = found_solution ? ExitCode::SUCCESS
                                      : ExitCode::SEARCH_UNSOLVED_INCOMPLETE;
        } catch (const std::exception& e) {
            std::println(
                std::cout,
                "Search aborted by exception: {}",
                e.what());
            throw;
        }
    } catch (const language::ContextError&) {
        exitcode = ExitCode::SEARCH_INPUT_ERROR;
    } catch (const downward::utils::InputError&) {
        exitcode = ExitCode::SEARCH_INPUT_ERROR;
    } catch (const downward::utils::OutOfMemoryException&) {
        exitcode = ExitCode::SEARCH_OUT_OF_MEMORY;
    } catch (const downward::utils::CriticalError&) {
        exitcode = ExitCode::SEARCH_CRITICAL_ERROR;
    } catch (const downward::utils::UnsupportedError&) {
        exitcode = ExitCode::SEARCH_UNSUPPORTED;
    } catch (const downward::utils::UnimplementedError&) {
        exitcode = ExitCode::SEARCH_UNIMPLEMENTED;
    } catch (const std::exception&) {
        exitcode = ExitCode::SEARCH_CRITICAL_ERROR;
    }

    report_exit_code_reentrant(exitcode);
    return static_cast<int>(exitcode);
}

// The help text of the feature expression, with the grammar of the language.
static std::string get_feature_expression_help()
{
    std::vector<std::string> quoted_keywords;
    for (const auto& keyword : language::keywords | std::views::keys) {
        quoted_keywords.push_back(std::format("'{}'", keyword));
    }

    return std::format(
        "A factory that produces a generic solver for the input planning "
        "task. This generic solver will then be run after it was created, "
        "which may for example output a policy.\n"
        "The solver factory is expressed using a formal expression "
        "language. The expression grammar is according to the BNF:\n"
        "\n"
        "EXPRESSION := LET_EXPRESSION | IF_EXPRESSION | USING_EXPRESSION | "
        "LAMBDA_EXPRESSION | FUNCTION_CALL | LIST_EXPRESSION | "
        "'(' EXPRESSION ')' | "
        "SIGN EXPRESSION | EXPRESSION OPERATOR EXPRESSION | NAME | BOOLEAN | "
        "STRING | INTEGER | FLOAT\n"
        "LET_EXPRESSION := 'let' VARIABLE_DEFINITION [ ',' "
        "VARIABLE_DEFINITION ]* 'in' EXPRESSION\n"
        "VARIABLE_DEFINITION := IDENTIFIER ':=' EXPRESSION\n"
        "IF_EXPRESSION := 'if' EXPRESSION 'then' EXPRESSION 'else' "
        "EXPRESSION\n"
        "USING_EXPRESSION := 'using' ( 'namespace' | 'enum' ) NAME "
        "[ ',' NAME ]* 'in' EXPRESSION\n"
        "LAMBDA_EXPRESSION := 'fun' '(' [ PARAMETER [ ',' PARAMETER ]* ] ')' "
        "[ '->' NAME ] ':' EXPRESSION\n"
        "PARAMETER := IDENTIFIER ':' NAME\n"
        "FUNCTION_CALL := EXPRESSION '(' [ ARGUMENTS ] ')'\n"
        "ARGUMENTS := EXPRESSION_LIST [ ',' KEYWORD_ARGUMENTS ] | "
        "KEYWORD_ARGUMENTS\n"
        "KEYWORD_ARGUMENTS := IDENTIFIER '=' EXPRESSION [ ',' IDENTIFIER "
        "'=' EXPRESSION ]*\n"
        "LIST_EXPRESSION := '[' [ EXPRESSION_LIST ] ']'\n"
        "EXPRESSION_LIST := EXPRESSION [ ',' EXPRESSION ]*\n"
        "SIGN := '+' | '-'\n"
        "OPERATOR := '+' | '-' | '*' | '/' | '%'\n"
        "NAME := [ '{0}' ] IDENTIFIER [ '{0}' IDENTIFIER ]*\n"
        "IDENTIFIER := ( LETTER | '_' ) [ LETTER | DIGIT | '_' ]* (except "
        "the keywords {1})\n"
        "BOOLEAN := 'true' | 'false'\n"
        "STRING := '\"' [ <any character except '\"' and '\\'> | '\\\\' | "
        "'\\\"' | '\\n' ]* '\"'\n"
        "INTEGER := DIGIT [ [ \"'\" ] DIGIT ]* [ LITERAL_SUFFIX ] | "
        "'infinity'\n"
        "FLOAT := ( DIGIT+ '.' DIGIT* [ EXPONENT ] | '.' DIGIT+ [ EXPONENT ] | "
        "DIGIT+ EXPONENT ) [ LITERAL_SUFFIX ]\n"
        "EXPONENT := 'e' [ '+' | '-' ] DIGIT+\n"
        "LITERAL_SUFFIX := '_' [ LETTER | DIGIT | '_' ]*\n"
        "\n"
        "Names can either be declared in let-expressions to be used within "
        "their body, pre-defined in a definitions file (see option "
        "--definitions-file) or are pre-defined by the planner itself and "
        "designate a specific planner feature, e.g., a specific solver "
        "factory implementation, or a value of an enum. The features and "
        "enums of the planner are declared in namespaces, e.g. "
        "probfd::solvers or downward::heuristics, and are named as in C++. A "
        "using-expression makes the names declared in the given namespaces, "
        "or the values of the given enums, available without qualifiers in "
        "its body. The operators '+', '-', '*', '/' and '%' compute with ints "
        "and "
        "doubles as in C++: '*', '/' and '%' bind more strongly than '+' and "
        "'-', all of them are left-associative, an int is converted into a "
        "double if the other operand is a double, and '%' only takes ints. An "
        "int operation is an error if an operand is infinite, if the result "
        "is not a finite int, or if it divides by zero. The digits of an "
        "integer may be separated by single "
        "quotes for readability, as in 1'000'000, which have no meaning. A "
        "literal suffix directly after a number applies the "
        "registered literal suffix with that name to the number, which is "
        "looked up like the name of a feature. For example, 10_k, 10_m and "
        "10_g are 10 multiplied by a thousand, a million and a billion. A "
        "lambda-expression defines a function whose parameters "
        "and result have the given types, which are named like features. "
        "Without a result type, the result has the type of the body. Its "
        "body can only use its parameters as variables. A lambda is called "
        "by the name of a variable it is bound to, with positional "
        "arguments, e.g. 'let f := fun(h : TaskHeuristicFactory) -> "
        "TaskSolverFactory: solvers{0}ilao(heuristic=h) in "
        "f(heuristics{0}blind_heuristic())'. By default, the expression is "
        "evaluated as the body of "
        "'using namespace probfd' (see option --using-namespace-probfd). All "
        "available pre-defined variables and expression types can be listed "
        "via the sub-command 'list-features' (see 'list-features --help'). "
        "The root expression must have type 'TaskSolverFactory'.\n\n"
        "Example:\nlet h := heuristics::pdbs_heuristic() in "
        "solvers::ilao(heuristic=h)\n\n"
        "Declares a variable h that is bound to the result of the "
        "expression heuristics::pdbs_heuristic(). "
        "Evaluates to a TaskSolverFactory that will create an instance of "
        "the iLAO* algorithm to solve the input task, which will use "
        "the heuristic for the task that is constructed with the "
        "TaskHeuristicFactory bound to h, here a probabilistic PDB "
        "heuristic (see also 'list-features TaskSolverFactory "
        "probfd::solvers::ilao probfd::heuristics::pdbs_heuristic').",
        language::SCOPE_RESOLUTION_OPERATOR,
        downward::utils::join(quoted_keywords, ", "));
}

void add_search_subcommand(argparse::ArgumentParser& arg_parser)
{
    argparse::ArgumentParser& search_parser = arg_parser.emplace_subparser(
        std::forward_as_tuple("search", "", argparse::default_arguments::help),
        search);

    search_parser.add_description("Runs the search component.");

    search_parser.add_argument("--max-search-time")
        .help("The maximum search time for the algorithm.")
        .metavar("DOUBLE")
        .default_value(std::numeric_limits<double>::infinity())
        .scan<'g', double>(0.0);

    search_parser.add_argument("--definitions-file")
        .help(
            "Path to a file in JSON format containing feature definitions. "
            "These definitions will be converted into a let expression "
            "containing the search string as its body.")
        .filepath()
        .metavar("FILEPATH");

    search_parser.add_argument("--using-namespace-probfd")
        .help(
            "If true, the search string, together with the definitions of the "
            "definitions file, is evaluated as 'using namespace probfd in "
            "...', so that the features and enums in the namespace probfd can "
            "be named without the qualifier 'probfd::'.")
        .metavar("BOOL")
        .flag()
        .default_value(true);

    search_parser.add_argument("--ignore-unused-definitions")
        .help(
            "If specified, unused definitions in let expressions of the search "
            "string are ignored and the corresponding component will not be "
            "constructed. By default, all expressions are evaluated, so "
            "even features ultimately not used by the solver factory are "
            "constructed.")
        .flag()
        .default_value(true);

    search_parser.add_argument("algorithm")
        .help(get_feature_expression_help())
        .required()
        .metavar("FEATURE_EXPRESSION");

    search_parser.add_argument("problem_file")
        .help(
            "The problem file in probabilistic SAS+ format. Note that PPDDL "
            "files are not directly supported. These must be translated into "
            "the SAS+ format first using the translator. "
            "See 'fast-downward.py --help' for more information on how to "
            "invoke the translator before running the search component.")
        .required()
        .filepath();
}

} // namespace probfd