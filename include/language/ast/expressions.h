#ifndef LANGUAGE_AST_EXPRESSIONS_H
#define LANGUAGE_AST_EXPRESSIONS_H

#include "language/ast/expression.h"

#include "language/token.h"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace language::ast {

class LetExpression : public Expression {
    std::vector<std::pair<std::string, std::unique_ptr<Expression>>>
        variable_definitions;
    std::unique_ptr<Expression> nested_value;

public:
    LetExpression(
        std::vector<std::pair<std::string, std::unique_ptr<Expression>>>
            variable_definitions,
        std::unique_ptr<Expression> nested_value);

    const std::vector<std::pair<std::string, std::unique_ptr<Expression>>>&
    get_variable_definitions() const;

    const Expression& get_nested_value() const;

private:
    void do_accept(ExpressionVisitor& visitor, void* result) const override;

    void do_accept(VoidExpressionVisitor& visitor) const override;
};

class FunctionCallExpression : public Expression {
    std::unique_ptr<Expression> callee;
    std::vector<std::unique_ptr<Expression>> positional_arguments;
    std::unordered_map<std::string, std::unique_ptr<Expression>>
        keyword_arguments;

public:
    FunctionCallExpression(
        std::unique_ptr<Expression> callee,
        std::vector<std::unique_ptr<Expression>>&& positional_arguments,
        std::unordered_map<std::string, std::unique_ptr<Expression>>&&
            keyword_arguments);

    const Expression& get_callee() const;

    const std::vector<std::unique_ptr<Expression>>&
    get_positional_arguments() const;

    const std::unordered_map<std::string, std::unique_ptr<Expression>>&
    get_keyword_arguments() const;

private:
    void do_accept(ExpressionVisitor& visitor, void* result) const override;

    void do_accept(VoidExpressionVisitor& visitor) const override;
};

class ListExpression : public Expression {
    std::vector<std::unique_ptr<Expression>> elements;

public:
    explicit ListExpression(
        std::vector<std::unique_ptr<Expression>>&& elements);

    const std::vector<std::unique_ptr<Expression>>& get_elements() const;

private:
    void do_accept(ExpressionVisitor& visitor, void* result) const override;

    void do_accept(VoidExpressionVisitor& visitor) const override;
};

class IdentifierExpression : public Expression {
    Token identifier;

public:
    explicit IdentifierExpression(Token identifier);

    const Token& get_identifier() const;

private:
    void do_accept(ExpressionVisitor& visitor, void* result) const override;

    void do_accept(VoidExpressionVisitor& visitor) const override;
};

class LiteralExpression : public Expression {
    Token value;

public:
    explicit LiteralExpression(Token value);

    const Token& get_value() const;

private:
    void do_accept(ExpressionVisitor& visitor, void* result) const override;

    void do_accept(VoidExpressionVisitor& visitor) const override;
};

class PrefixExpression : public Expression {
    Token expr_operator;
    std::unique_ptr<Expression> operand;

public:
    explicit PrefixExpression(
        Token expr_operator,
        std::unique_ptr<Expression> operand);

    const Token& get_operator() const;

    const Expression& get_operand() const;

private:
    void do_accept(ExpressionVisitor& visitor, void* result) const override;

    void do_accept(VoidExpressionVisitor& visitor) const override;
};

} // namespace language::ast
#endif
