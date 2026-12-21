#include "language/ast/expressions.h"

#include "language/ast/expression_visitor.h"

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
    std::unique_ptr<Expression> callee,
    vector<std::unique_ptr<Expression>>&& positional_arguments,
    unordered_map<string, std::unique_ptr<Expression>>&& keyword_arguments)
    : callee(std::move(callee))
    , positional_arguments(std::move(positional_arguments))
    , keyword_arguments(std::move(keyword_arguments))
{
}

const Expression& FunctionCallExpression::get_callee() const
{
    return *callee;
}

const std::vector<std::unique_ptr<Expression>>&
FunctionCallExpression::get_positional_arguments() const
{
    return positional_arguments;
}

const std::unordered_map<std::string, std::unique_ptr<Expression>>&
FunctionCallExpression::get_keyword_arguments() const
{
    return keyword_arguments;
}

void FunctionCallExpression::do_accept(ExpressionVisitor& visitor, void* result)
    const
{
    visitor.visit(*this, result);
}

void FunctionCallExpression::do_accept(VoidExpressionVisitor& visitor) const
{
    visitor.visit_function_call(*this);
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

IdentifierExpression::IdentifierExpression(Token identifier)
    : identifier(std::move(identifier))
{
}

const Token& IdentifierExpression::get_identifier() const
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

LiteralExpression::LiteralExpression(Token value)
    : value(std::move(value))
{
}

const Token& LiteralExpression::get_value() const
{
    return value;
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

} // namespace language::ast
