#include "language/ast/ast_pretty_printer.h"

#include "language/ast/expressions.h"

#include "language/qualified_names.h"
#include "language/token.h"

#include <ostream>
#include <print>
#include <string>
#include <utility>
#include <vector>

namespace language::ast {

namespace {

// Calls print_element for each element, and prints ", " between them.
template <typename Range, typename F>
void print_separated(std::ostream& out, const Range& range, F print_element)
{
    bool first = true;
    for (const auto& element : range) {
        if (!first) std::print(out, ", ");
        first = false;
        print_element(element);
    }
}

} // namespace

AstPrettyPrinter::AstPrettyPrinter(std::ostream& out, std::size_t indent)
    : out(out)
    , indent(indent)
{
}

void AstPrettyPrinter::visit_let(const LetExpression& expression)
{
    print_indent();
    std::println(out, "let");

    bool first = true;
    for (const auto& [variable_name, variable_definition] :
         expression.get_variable_definitions()) {
        if (!first) std::println(out, ",");
        first = false;
        std::print(out, "{:{}}{} := ", "", indent + 4, variable_name);
        print(*variable_definition, 0);
    }

    std::println(out);
    print_indent();
    std::println(out, "in");
    print(expression.get_nested_value(), indent + 4);
}

void AstPrettyPrinter::visit_direct_function_call(
    const DirectFunctionCallExpression& expression)
{
    print_indent();
    std::print(out, "{}", expression.get_callee().to_string());
    print_arguments(expression);
}

void AstPrettyPrinter::visit_indirect_function_call(
    const IndirectFunctionCallExpression& expression)
{
    print(expression.get_callee(), indent);
    print_arguments(expression);
}

void AstPrettyPrinter::print_arguments(const FunctionCallExpression& expression)
{
    std::print(out, "(");

    const auto& positional_arguments = expression.get_positional_arguments();
    print_separated(out, positional_arguments, [&](const auto& argument) {
        print(*argument, 0);
    });

    const auto& keyword_arguments = expression.get_keyword_arguments();
    if (!positional_arguments.empty() && !keyword_arguments.empty()) {
        std::print(out, ", ");
    }
    print_separated(out, keyword_arguments, [&](const auto& argument) {
        const auto& [keyword, value] = argument;
        std::print(out, "{}=", keyword);
        print(*value, 0);
    });

    std::print(out, ")");
}

void AstPrettyPrinter::visit_list(const ListExpression& expression)
{
    print_indent();
    std::print(out, "[");
    print_separated(out, expression.get_elements(), [&](const auto& element) {
        print(*element, 0);
    });
    std::print(out, "]");
}

void AstPrettyPrinter::visit_identifier(const IdentifierExpression& expression)
{
    print_indent();
    std::print(out, "{}", expression.get_identifier().to_string());
}

void AstPrettyPrinter::visit_literal(const LiteralExpression& expression)
{
    print_indent();
    std::print(out, "{}", expression.get_value().content);
    if (const auto& suffix = expression.get_suffix()) {
        std::print(out, "{}", *suffix);
    }
}

void AstPrettyPrinter::visit_prefix(const PrefixExpression& expression)
{
    print_indent();
    std::print(out, "{}", expression.get_operator().content);
    print(expression.get_operand(), 0);
}

void AstPrettyPrinter::visit_binary(const BinaryExpression& expression)
{
    print_indent();
    print(expression.get_left(), 0);
    std::print(out, " {} ", expression.get_operator().content);
    print(expression.get_right(), 0);
}

void AstPrettyPrinter::visit_parenthesized(
    const ParenthesizedExpression& expression)
{
    print_indent();
    std::print(out, "(");
    print(expression.get_expression(), 0);
    std::print(out, ")");
}

void AstPrettyPrinter::visit_conditional(
    const ConditionalExpression& expression)
{
    print_indent();
    std::print(out, "if ");
    print(expression.get_condition(), 0);
    std::print(out, " then ");
    print(expression.get_then_branch(), 0);
    std::print(out, " else ");
    print(expression.get_else_branch(), 0);
}

void AstPrettyPrinter::visit_using(const UsingExpression& expression)
{
    print_indent();
    std::print(out, "using namespace ");
    print_separated(
        out,
        expression.get_namespaces(),
        [&](const std::vector<std::string>& path) {
            std::print(out, "{}", format_qualified_name(path));
        });
    std::print(out, " in ");
    print(expression.get_nested_value(), 0);
}

void AstPrettyPrinter::visit_using_enum(const UsingEnumExpression& expression)
{
    print_indent();
    std::print(out, "using enum ");
    print_separated(
        out,
        expression.get_enums(),
        [&](const QualifiedName& name) {
            std::print(out, "{}", name.to_string());
        });
    std::print(out, " in ");
    print(expression.get_nested_value(), 0);
}

void AstPrettyPrinter::visit_lambda(const LambdaExpression& expression)
{
    print_indent();
    std::print(out, "fun(");
    print_separated(
        out,
        expression.get_parameters(),
        [&](const LambdaParameter& parameter) {
            std::print(
                out,
                "{} : {}",
                parameter.name,
                parameter.type.to_string());
        });
    std::print(out, ")");
    if (const auto& return_type = expression.get_return_type()) {
        std::print(out, " -> {}", return_type->to_string());
    }
    std::print(out, ": ");
    print(expression.get_body(), 0);
}

void AstPrettyPrinter::visit_convert(const ConvertExpression& expression)
{
    print_indent();
    std::print(out, "convert<{}>(", expression.get_type().to_string());
    print(expression.get_value(), 0);
    std::print(out, ")");
}

void AstPrettyPrinter::print(
    const Expression& expression,
    std::size_t nested_indent)
{
    std::swap(indent, nested_indent);
    (*this)(expression);
    std::swap(indent, nested_indent);
}

void AstPrettyPrinter::print_indent()
{
    std::print(out, "{:{}}", "", indent);
}

} // namespace language::ast
