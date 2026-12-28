#ifndef LANGUAGE_AST_EXPRESSIONS_H
#define LANGUAGE_AST_EXPRESSIONS_H

#include "language/ast/expression.h"

#include "language/token.h"

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace language::ast {

/*
  A name with optional namespace qualifiers, as in a::b::f. An absolute name
  starts with '::' and is looked up in the global namespace only.
*/
struct QualifiedName {
    bool absolute = false;
    std::vector<std::string> qualifiers;
    std::string name;

    bool is_qualified() const;

    // The name as written, e.g. "::a::f".
    std::string to_string() const;
};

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

// The keyword arguments of a call, in the order in which they are written.
using KeywordArguments =
    std::vector<std::pair<std::string, std::unique_ptr<Expression>>>;

/*
  A call, with its arguments. The derived classes distinguish the calls by
  their callee.
*/
class FunctionCallExpression : public Expression {
    std::vector<std::unique_ptr<Expression>> positional_arguments;
    KeywordArguments keyword_arguments;

protected:
    FunctionCallExpression(
        std::vector<std::unique_ptr<Expression>>&& positional_arguments,
        KeywordArguments&& keyword_arguments);

public:
    const std::vector<std::unique_ptr<Expression>>&
    get_positional_arguments() const;

    const KeywordArguments& get_keyword_arguments() const;
};

/*
  A call whose callee is a name, as in f(...) or a::f(...). An unqualified name
  names the innermost variable or enumerator with this name or, if there is
  none, a feature. A qualified name never names a variable. The call
  of a feature is resolved statically, so its arguments may be passed by
  keyword, and the arguments with a default value may be omitted. The call of
  a variable calls its function value like an indirect call.
*/
class DirectFunctionCallExpression : public FunctionCallExpression {
    QualifiedName callee;

public:
    DirectFunctionCallExpression(
        QualifiedName callee,
        std::vector<std::unique_ptr<Expression>>&& positional_arguments,
        KeywordArguments&& keyword_arguments);

    const QualifiedName& get_callee() const;

private:
    void do_accept(ExpressionVisitor& visitor, void* result) const override;

    void do_accept(VoidExpressionVisitor& visitor) const override;
};

/*
  A call whose callee is any other expression, as in f()(...) or (f)(...). The
  callee is a function value, which is only known at run time. Its type does
  not contain the names and default values of the parameters, so all arguments
  must be passed by position.
*/
class IndirectFunctionCallExpression : public FunctionCallExpression {
    std::unique_ptr<Expression> callee;

public:
    IndirectFunctionCallExpression(
        std::unique_ptr<Expression> callee,
        std::vector<std::unique_ptr<Expression>>&& positional_arguments,
        KeywordArguments&& keyword_arguments);

    const Expression& get_callee() const;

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

/*
  A name used as a value: a variable, an enumerator or a feature. Qualified
  names never name variables.
*/
class IdentifierExpression : public Expression {
    QualifiedName identifier;

public:
    explicit IdentifierExpression(QualifiedName identifier);

    const QualifiedName& get_identifier() const;

private:
    void do_accept(ExpressionVisitor& visitor, void* result) const override;

    void do_accept(VoidExpressionVisitor& visitor) const override;
};

/*
  A literal. A number may have a literal suffix, as in 10_k, which names the
  registered literal suffix that is applied to the number.
*/
class LiteralExpression : public Expression {
    Token value;
    std::optional<std::string> suffix;

public:
    explicit LiteralExpression(
        Token value,
        std::optional<std::string> suffix = std::nullopt);

    const Token& get_value() const;

    const std::optional<std::string>& get_suffix() const;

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

// The expression 'left op right' of a binary operator, like '1 + 2'.
class BinaryExpression : public Expression {
    std::unique_ptr<Expression> left;
    Token expr_operator;
    std::unique_ptr<Expression> right;

public:
    BinaryExpression(
        std::unique_ptr<Expression> left,
        Token expr_operator,
        std::unique_ptr<Expression> right);

    const Expression& get_left() const;

    const Token& get_operator() const;

    const Expression& get_right() const;

private:
    void do_accept(ExpressionVisitor& visitor, void* result) const override;

    void do_accept(VoidExpressionVisitor& visitor) const override;
};

/*
  The expression 'using namespace a, b::c in x'. Within x, the features of the
  namespaces can be named without qualifiers, as after a using-directive in
  C++.
*/
class UsingExpression : public Expression {
    std::vector<std::vector<std::string>> namespaces;
    std::unique_ptr<Expression> nested_value;

public:
    UsingExpression(
        std::vector<std::vector<std::string>> namespaces,
        std::unique_ptr<Expression> nested_value);

    const std::vector<std::vector<std::string>>& get_namespaces() const;

    const Expression& get_nested_value() const;

private:
    void do_accept(ExpressionVisitor& visitor, void* result) const override;

    void do_accept(VoidExpressionVisitor& visitor) const override;
};

/*
  The expression 'using enum a::E, F in x'. Within x, the enumerators of the
  enums can be named without qualifiers, as after a using-enum-declaration in
  a block scope in C++: they hide the declarations of the enclosing scopes.
*/
class UsingEnumExpression : public Expression {
    std::vector<QualifiedName> enums;
    std::unique_ptr<Expression> nested_value;

public:
    UsingEnumExpression(
        std::vector<QualifiedName> enums,
        std::unique_ptr<Expression> nested_value);

    const std::vector<QualifiedName>& get_enums() const;

    const Expression& get_nested_value() const;

private:
    void do_accept(ExpressionVisitor& visitor, void* result) const override;

    void do_accept(VoidExpressionVisitor& visitor) const override;
};

// A parameter of a lambda expression: its name and the name of its type.
struct LambdaParameter {
    std::string name;
    QualifiedName type;
};

/*
  The lambda expression 'fun(x_1 : T_1, ..., x_n : T_n) -> R: body'. The
  types of the parameters and the return type R are named like identifiers.
  The return type may be left out, as in 'fun(x : T): body', and is then the
  type of the body. The body extends as far as possible.
*/
class LambdaExpression : public Expression {
    std::vector<LambdaParameter> parameters;
    std::optional<QualifiedName> return_type;
    std::unique_ptr<Expression> body;

public:
    LambdaExpression(
        std::vector<LambdaParameter> parameters,
        std::optional<QualifiedName> return_type,
        std::unique_ptr<Expression> body);

    const std::vector<LambdaParameter>& get_parameters() const;

    // The return type, if it is given.
    const std::optional<QualifiedName>& get_return_type() const;

    const Expression& get_body() const;

private:
    void do_accept(ExpressionVisitor& visitor, void* result) const override;

    void do_accept(VoidExpressionVisitor& visitor) const override;
};

/*
  The explicit conversion 'convert<T>(value)' of the value into the type T. It
  allows the conversions that are also applied implicitly, and it does nothing
  if the value already has the type T.
*/
class ConvertExpression : public Expression {
    QualifiedName type;
    std::unique_ptr<Expression> value;

public:
    ConvertExpression(QualifiedName type, std::unique_ptr<Expression> value);

    // The name of the type into which the value is converted.
    const QualifiedName& get_type() const;

    const Expression& get_value() const;

private:
    void do_accept(ExpressionVisitor& visitor, void* result) const override;

    void do_accept(VoidExpressionVisitor& visitor) const override;
};

/*
  The conditional expression 'if condition then x else y'. Only the branch
  that the condition selects is evaluated.
*/
class ConditionalExpression : public Expression {
    std::unique_ptr<Expression> condition;
    std::unique_ptr<Expression> then_branch;
    std::unique_ptr<Expression> else_branch;

public:
    ConditionalExpression(
        std::unique_ptr<Expression> condition,
        std::unique_ptr<Expression> then_branch,
        std::unique_ptr<Expression> else_branch);

    const Expression& get_condition() const;

    const Expression& get_then_branch() const;

    const Expression& get_else_branch() const;

private:
    void do_accept(ExpressionVisitor& visitor, void* result) const override;

    void do_accept(VoidExpressionVisitor& visitor) const override;
};

/*
  An expression in parentheses. It has the value of the enclosed expression,
  but is not an identifier, so (f)(...) is an indirect call.
*/
class ParenthesizedExpression : public Expression {
    std::unique_ptr<Expression> expression;

public:
    explicit ParenthesizedExpression(std::unique_ptr<Expression> expression);

    const Expression& get_expression() const;

private:
    void do_accept(ExpressionVisitor& visitor, void* result) const override;

    void do_accept(VoidExpressionVisitor& visitor) const override;
};

} // namespace language::ast
#endif
