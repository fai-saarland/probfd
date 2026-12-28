#include "language/ast/expressions.h"

#include "language/ast/expression_visitor.h"

#include "language/keywords.h"

#include <format>

#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

using namespace std;

namespace language::ast {

LetExpression::LetExpression(
    std::vector<std::pair<std::string, std::unique_ptr<Expression>>>
        variable_definitions,
    std::unique_ptr<Expression> nested_value)
    : variable_definitions(std::move(variable_definitions))
    , nested_value(std::move(nested_value))
{
}

const std::vector<std::pair<std::string, std::unique_ptr<Expression>>>&
LetExpression::get_variable_definitions() const
{
    return variable_definitions;
}

const Expression& LetExpression::get_nested_value() const
{
    return *nested_value;
}

void LetExpression::do_accept(ExpressionVisitor& visitor, void* result) const
{
    visitor.visit(*this, result);
}

void LetExpression::do_accept(VoidExpressionVisitor& visitor) const
{
    visitor.visit_let(*this);
}

FunctionCallExpression::FunctionCallExpression(
    vector<std::unique_ptr<Expression>>&& positional_arguments,
    KeywordArguments&& keyword_arguments)
    : positional_arguments(std::move(positional_arguments))
    , keyword_arguments(std::move(keyword_arguments))
{
}

const std::vector<std::unique_ptr<Expression>>&
FunctionCallExpression::get_positional_arguments() const
{
    return positional_arguments;
}

const KeywordArguments& FunctionCallExpression::get_keyword_arguments() const
{
    return keyword_arguments;
}

bool QualifiedName::is_qualified() const
{
    return absolute || !qualifiers.empty();
}

string QualifiedName::to_string() const
{
    vector<string> path = qualifiers;
    path.push_back(name);
    const string relative_name = format_qualified_name(path);
    return absolute
               ? std::format("{}{}", SCOPE_RESOLUTION_OPERATOR, relative_name)
               : relative_name;
}

DirectFunctionCallExpression::DirectFunctionCallExpression(
    QualifiedName callee,
    vector<std::unique_ptr<Expression>>&& positional_arguments,
    KeywordArguments&& keyword_arguments)
    : FunctionCallExpression(
          std::move(positional_arguments),
          std::move(keyword_arguments))
    , callee(std::move(callee))
{
}

const QualifiedName& DirectFunctionCallExpression::get_callee() const
{
    return callee;
}

void DirectFunctionCallExpression::do_accept(
    ExpressionVisitor& visitor,
    void* result) const
{
    visitor.visit(*this, result);
}

void DirectFunctionCallExpression::do_accept(
    VoidExpressionVisitor& visitor) const
{
    visitor.visit_direct_function_call(*this);
}

IndirectFunctionCallExpression::IndirectFunctionCallExpression(
    std::unique_ptr<Expression> callee,
    vector<std::unique_ptr<Expression>>&& positional_arguments,
    KeywordArguments&& keyword_arguments)
    : FunctionCallExpression(
          std::move(positional_arguments),
          std::move(keyword_arguments))
    , callee(std::move(callee))
{
}

const Expression& IndirectFunctionCallExpression::get_callee() const
{
    return *callee;
}

void IndirectFunctionCallExpression::do_accept(
    ExpressionVisitor& visitor,
    void* result) const
{
    visitor.visit(*this, result);
}

void IndirectFunctionCallExpression::do_accept(
    VoidExpressionVisitor& visitor) const
{
    visitor.visit_indirect_function_call(*this);
}

ListExpression::ListExpression(vector<std::unique_ptr<Expression>>&& elements)
    : elements(std::move(elements))
{
}

const std::vector<std::unique_ptr<Expression>>&
ListExpression::get_elements() const
{
    return elements;
}

void ListExpression::do_accept(ExpressionVisitor& visitor, void* result) const
{
    visitor.visit(*this, result);
}

void ListExpression::do_accept(VoidExpressionVisitor& visitor) const
{
    visitor.visit_list(*this);
}

IdentifierExpression::IdentifierExpression(QualifiedName identifier)
    : identifier(std::move(identifier))
{
}

const QualifiedName& IdentifierExpression::get_identifier() const
{
    return identifier;
}

void IdentifierExpression::do_accept(ExpressionVisitor& visitor, void* result)
    const
{
    visitor.visit(*this, result);
}

void IdentifierExpression::do_accept(VoidExpressionVisitor& visitor) const
{
    visitor.visit_identifier(*this);
}

LiteralExpression::LiteralExpression(
    Token value,
    std::optional<std::string> suffix)
    : value(std::move(value))
    , suffix(std::move(suffix))
{
}

const Token& LiteralExpression::get_value() const
{
    return value;
}

const std::optional<std::string>& LiteralExpression::get_suffix() const
{
    return suffix;
}

void LiteralExpression::do_accept(ExpressionVisitor& visitor, void* result)
    const
{
    visitor.visit(*this, result);
}

void LiteralExpression::do_accept(VoidExpressionVisitor& visitor) const
{
    visitor.visit_literal(*this);
}

PrefixExpression::PrefixExpression(
    Token expr_operator,
    std::unique_ptr<Expression> operand)
    : expr_operator(std::move(expr_operator))
    , operand(std::move(operand))
{
}

const Token& PrefixExpression::get_operator() const
{
    return expr_operator;
}

const Expression& PrefixExpression::get_operand() const
{
    return *operand;
}

void PrefixExpression::do_accept(ExpressionVisitor& visitor, void* result) const
{
    visitor.visit(*this, result);
}

void PrefixExpression::do_accept(VoidExpressionVisitor& visitor) const
{
    visitor.visit_prefix(*this);
}

BinaryExpression::BinaryExpression(
    std::unique_ptr<Expression> left,
    Token expr_operator,
    std::unique_ptr<Expression> right)
    : left(std::move(left))
    , expr_operator(std::move(expr_operator))
    , right(std::move(right))
{
}

const Expression& BinaryExpression::get_left() const
{
    return *left;
}

const Token& BinaryExpression::get_operator() const
{
    return expr_operator;
}

const Expression& BinaryExpression::get_right() const
{
    return *right;
}

void BinaryExpression::do_accept(ExpressionVisitor& visitor, void* result) const
{
    visitor.visit(*this, result);
}

void BinaryExpression::do_accept(VoidExpressionVisitor& visitor) const
{
    visitor.visit_binary(*this);
}

UsingExpression::UsingExpression(
    vector<vector<string>> namespaces,
    std::unique_ptr<Expression> nested_value)
    : namespaces(std::move(namespaces))
    , nested_value(std::move(nested_value))
{
}

const vector<vector<string>>& UsingExpression::get_namespaces() const
{
    return namespaces;
}

const Expression& UsingExpression::get_nested_value() const
{
    return *nested_value;
}

void UsingExpression::do_accept(ExpressionVisitor& visitor, void* result) const
{
    visitor.visit(*this, result);
}

void UsingExpression::do_accept(VoidExpressionVisitor& visitor) const
{
    visitor.visit_using(*this);
}

UsingEnumExpression::UsingEnumExpression(
    vector<QualifiedName> enums,
    std::unique_ptr<Expression> nested_value)
    : enums(std::move(enums))
    , nested_value(std::move(nested_value))
{
}

const vector<QualifiedName>& UsingEnumExpression::get_enums() const
{
    return enums;
}

const Expression& UsingEnumExpression::get_nested_value() const
{
    return *nested_value;
}

void UsingEnumExpression::do_accept(ExpressionVisitor& visitor, void* result)
    const
{
    visitor.visit(*this, result);
}

void UsingEnumExpression::do_accept(VoidExpressionVisitor& visitor) const
{
    visitor.visit_using_enum(*this);
}

LambdaExpression::LambdaExpression(
    vector<LambdaParameter> parameters,
    std::optional<QualifiedName> return_type,
    std::unique_ptr<Expression> body)
    : parameters(std::move(parameters))
    , return_type(std::move(return_type))
    , body(std::move(body))
{
}

const vector<LambdaParameter>& LambdaExpression::get_parameters() const
{
    return parameters;
}

const std::optional<QualifiedName>& LambdaExpression::get_return_type() const
{
    return return_type;
}

const Expression& LambdaExpression::get_body() const
{
    return *body;
}

void LambdaExpression::do_accept(ExpressionVisitor& visitor, void* result) const
{
    visitor.visit(*this, result);
}

void LambdaExpression::do_accept(VoidExpressionVisitor& visitor) const
{
    visitor.visit_lambda(*this);
}

ConvertExpression::ConvertExpression(
    QualifiedName type,
    std::unique_ptr<Expression> value)
    : type(std::move(type))
    , value(std::move(value))
{
}

const QualifiedName& ConvertExpression::get_type() const
{
    return type;
}

const Expression& ConvertExpression::get_value() const
{
    return *value;
}

void ConvertExpression::do_accept(ExpressionVisitor& visitor, void* result)
    const
{
    visitor.visit(*this, result);
}

void ConvertExpression::do_accept(VoidExpressionVisitor& visitor) const
{
    visitor.visit_convert(*this);
}

ConditionalExpression::ConditionalExpression(
    std::unique_ptr<Expression> condition,
    std::unique_ptr<Expression> then_branch,
    std::unique_ptr<Expression> else_branch)
    : condition(std::move(condition))
    , then_branch(std::move(then_branch))
    , else_branch(std::move(else_branch))
{
}

const Expression& ConditionalExpression::get_condition() const
{
    return *condition;
}

const Expression& ConditionalExpression::get_then_branch() const
{
    return *then_branch;
}

const Expression& ConditionalExpression::get_else_branch() const
{
    return *else_branch;
}

void ConditionalExpression::do_accept(ExpressionVisitor& visitor, void* result)
    const
{
    visitor.visit(*this, result);
}

void ConditionalExpression::do_accept(VoidExpressionVisitor& visitor) const
{
    visitor.visit_conditional(*this);
}

ParenthesizedExpression::ParenthesizedExpression(
    std::unique_ptr<Expression> expression)
    : expression(std::move(expression))
{
}

const Expression& ParenthesizedExpression::get_expression() const
{
    return *expression;
}

void ParenthesizedExpression::do_accept(
    ExpressionVisitor& visitor,
    void* result) const
{
    visitor.visit(*this, result);
}

void ParenthesizedExpression::do_accept(VoidExpressionVisitor& visitor) const
{
    visitor.visit_parenthesized(*this);
}

} // namespace language::ast
