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
        print_inline(*variable_definition, indent + 4);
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
    // The callee starts the expression, so it is printed like it.
    (*this)(expression.get_callee());
    print_arguments(expression);
}

void AstPrettyPrinter::print_arguments(const FunctionCallExpression& expression)
{
    std::print(out, "(");

    const auto& positional_arguments = expression.get_positional_arguments();
    print_separated(out, positional_arguments, [&](const auto& argument) {
        print_inline(*argument);
    });

    const auto& keyword_arguments = expression.get_keyword_arguments();
    if (!positional_arguments.empty() && !keyword_arguments.empty()) {
        std::print(out, ", ");
    }
    print_separated(out, keyword_arguments, [&](const auto& argument) {
        const auto& [keyword, value] = argument;
        std::print(out, "{}=", keyword);
        print_inline(*value);
    });

    std::print(out, ")");
}

void AstPrettyPrinter::visit_list(const ListExpression& expression)
{
    print_indent();
    std::print(out, "[");
    print_separated(out, expression.get_elements(), [&](const auto& element) {
        print_inline(*element);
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
    print_inline(expression.get_operand());
}

void AstPrettyPrinter::visit_binary(const BinaryExpression& expression)
{
    print_indent();
    print_inline(expression.get_left());
    std::print(out, " {} ", expression.get_operator().content);
    print_inline(expression.get_right());
}

void AstPrettyPrinter::visit_parenthesized(
    const ParenthesizedExpression& expression)
{
    print_indent();
    std::print(out, "(");
    print_inline(expression.get_expression());
    std::print(out, ")");
}

void AstPrettyPrinter::visit_conditional(
    const ConditionalExpression& expression)
{
    print_indent();
    std::print(out, "if ");
    print_inline(expression.get_condition());
    std::print(out, " then ");
    print_inline(expression.get_then_branch());
    std::print(out, " else ");
    print_inline(expression.get_else_branch());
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
    print_inline(expression.get_nested_value());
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
    print_inline(expression.get_nested_value());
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
    print_inline(expression.get_body());
}

void AstPrettyPrinter::visit_convert(const ConvertExpression& expression)
{
    print_indent();
    std::print(out, "convert<{}>(", expression.get_type().to_string());
    print_inline(expression.get_value());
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

void AstPrettyPrinter::print_inline(
    const Expression& expression,
    std::size_t nested_indent)
{
    line_is_indented = true;
    print(expression, nested_indent);
}

void AstPrettyPrinter::print_inline(const Expression& expression)
{
    print_inline(expression, indent);
}

void AstPrettyPrinter::print_indent()
{
    if (line_is_indented) {
        line_is_indented = false;
    } else {
        std::print(out, "{:{}}", "", indent);
    }
}

} // namespace language::ast
