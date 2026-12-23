#include "language/ast/expression_dumper.h"

#include "language/ast/expressions.h"

#include "language/keywords.h"
#include "language/token.h"

#include <format>
#include <iostream>
#include <ranges>
#include <string_view>
#include <utility>

namespace language::ast {

ExpressionDumper::ExpressionDumper(std::string indent)
    : indent(std::move(indent))
{
}

void ExpressionDumper::visit_let(const LetExpression& expression)
{
    std::cout << indent << "LET:";

    const std::string nested_indent = std::format("| {}", indent);

    for (const auto& [variable_name, variable_definition] :
         expression.get_variable_definitions()) {
        std::cout << variable_name << " = " << std::endl;
        dump(*variable_definition, nested_indent);
    }

    std::cout << nested_indent << "IN:" << std::endl;
    dump(expression.get_nested_value(), std::format("| {}", nested_indent));
}

void ExpressionDumper::visit_direct_function_call(
    const DirectFunctionCallExpression& expression)
{
    std::cout << indent << "FUNC: " << expression.get_callee().to_string()
              << std::endl;
    dump_arguments(expression);
}

void ExpressionDumper::visit_indirect_function_call(
    const IndirectFunctionCallExpression& expression)
{
    std::cout << indent << "FUNC:" << std::endl;
    dump(expression.get_callee(), std::format("| {}", indent));
    dump_arguments(expression);
}

void ExpressionDumper::dump_arguments(const FunctionCallExpression& expression)
{
    const std::string nested_indent = std::format("| {}", indent);

    std::cout << nested_indent << "POSITIONAL ARGS:" << std::endl;
    for (const auto& argument : expression.get_positional_arguments()) {
        dump(*argument, std::format("| {}", nested_indent));
    }

    std::cout << nested_indent << "KEYWORD ARGS:" << std::endl;
    for (const auto& [keyword, argument] : expression.get_keyword_arguments()) {
        std::cout << nested_indent << keyword << " = " << std::endl;
        dump(*argument, std::format("| {}", nested_indent));
    }
}

void ExpressionDumper::visit_list(const ListExpression& expression)
{
    std::cout << indent << "LIST:" << std::endl;

    const std::string nested_indent = std::format("| {}", indent);

    for (const auto& element : expression.get_elements()) {
        dump(*element, nested_indent);
    }
}

void ExpressionDumper::visit_identifier(const IdentifierExpression& expression)
{
    std::cout << indent
              << "Identifier: " << expression.get_identifier().to_string()
              << std::endl;
}

void ExpressionDumper::visit_using_enum(const UsingEnumExpression& expression)
{
    std::cout << indent << "USING ENUM:";
    for (const QualifiedName& name : expression.get_enums()) {
        std::cout << ' ' << name.to_string();
    }
    std::cout << std::endl;
    std::cout << indent << "IN:" << std::endl;
    dump(expression.get_nested_value(), std::format("| {}", indent));
}

void ExpressionDumper::visit_lambda(const LambdaExpression& expression)
{
    std::cout << indent << "LAMBDA: (";
    bool first = true;
    for (const LambdaParameter& parameter : expression.get_parameters()) {
        if (!first) std::cout << ", ";
        first = false;
        std::cout << parameter.name << " : " << parameter.type.to_string();
    }
    std::cout << ")";
    if (const auto& return_type = expression.get_return_type()) {
        std::cout << " -> " << return_type->to_string();
    }
    std::cout << std::endl;
    std::cout << indent << "BODY:" << std::endl;
    dump(expression.get_body(), std::format("| {}", indent));
}

void ExpressionDumper::visit_using(const UsingExpression& expression)
{
    std::cout << indent << "USING NAMESPACE:";
    for (const auto& path : expression.get_namespaces()) {
        std::cout << ' ' << format_qualified_name(path);
    }
    std::cout << std::endl;
    std::cout << indent << "IN:" << std::endl;
    dump(expression.get_nested_value(), std::format("| {}", indent));
}

void ExpressionDumper::visit_literal(const LiteralExpression& expression)
{
    const Token& value = expression.get_value();
    std::cout << indent << token_type_name(value.type) << ": " << value.content;
    if (const auto& suffix = expression.get_suffix()) {
        std::cout << " SUFFIX: " << *suffix;
    }
    std::cout << std::endl;
}

void ExpressionDumper::visit_prefix(const PrefixExpression& expression)
{
    std::cout << indent << "UNARY: " << expression.get_operator().content
              << std::endl;
}

void ExpressionDumper::visit_binary(const BinaryExpression& expression)
{
    std::cout << indent << "BINARY: " << expression.get_operator().content
              << std::endl;
    dump(expression.get_left(), std::format("| {}", indent));
    dump(expression.get_right(), std::format("| {}", indent));
}

void ExpressionDumper::visit_parenthesized(
    const ParenthesizedExpression& expression)
{
    std::cout << indent << "PARENTHESIZED:" << std::endl;
    dump(expression.get_expression(), std::format("| {}", indent));
}

void ExpressionDumper::visit_conditional(
    const ConditionalExpression& expression)
{
    const std::string nested_indent = std::format("| {}", indent);

    std::cout << indent << "IF:" << std::endl;
    dump(expression.get_condition(), nested_indent);
    std::cout << indent << "THEN:" << std::endl;
    dump(expression.get_then_branch(), nested_indent);
    std::cout << indent << "ELSE:" << std::endl;
    dump(expression.get_else_branch(), nested_indent);
}

void ExpressionDumper::dump(
    const Expression& expression,
    std::string nested_indent)
{
    std::swap(indent, nested_indent);
    (*this)(expression);
    std::swap(indent, nested_indent);
}

} // namespace language::ast
