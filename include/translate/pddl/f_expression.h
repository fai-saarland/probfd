#ifndef TRANSLATE_PDDL_F_EXPRESSION_H
#define TRANSLATE_PDDL_F_EXPRESSION_H

#include "translate/rational.h"

#include <memory>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

namespace translate::pddl {

class Expression;

using ExpressionPtr = std::shared_ptr<const Expression>;

// A numeric expression, like Expression in f_expression.py. Immutable.
class Expression {
public:
    virtual ~Expression() = default;

    // The text of the expression, as str() in Python.
    virtual std::string to_string() const = 0;

    void dump(std::ostream& out, std::string_view indent = "  ") const;

    // Expressions are equal if they have the same class and members.
    friend bool operator==(const Expression& left, const Expression& right);

protected:
    /*
      Whether the members of the subclass are equal. The other expression has
      the same class.
    */
    virtual bool equal_members(const Expression& other) const = 0;
};

class NumericConstant : public Expression {
    Rational value;

public:
    explicit NumericConstant(Rational value);

    const Rational& get_value() const;

    std::string to_string() const override;

protected:
    bool equal_members(const Expression& other) const override;
};

// A function applied to objects or variables.
class PrimitiveNumericExpression : public Expression {
    std::string symbol;
    std::vector<std::string> args;

public:
    PrimitiveNumericExpression(
        std::string symbol,
        std::vector<std::string> args);

    const std::string& get_symbol() const;

    const std::vector<std::string>& get_args() const;

    std::string to_string() const override;

protected:
    bool equal_members(const Expression& other) const override;
};

// An operation, one of '+', '-' and '*', applied to the arguments in turn.
class ArithmeticExpression : public Expression {
    std::string operation;
    std::vector<ExpressionPtr> args;

public:
    ArithmeticExpression(
        std::string operation,
        std::vector<ExpressionPtr> args);

    const std::string& get_operation() const;

    const std::vector<ExpressionPtr>& get_args() const;

    std::string to_string() const override;

protected:
    bool equal_members(const Expression& other) const override;
};

// The unary operation '+' or '-' applied to an argument.
class UnaryArithmeticExpression : public Expression {
    std::string operation;
    ExpressionPtr arg;

public:
    UnaryArithmeticExpression(std::string operation, ExpressionPtr arg);

    const std::string& get_operation() const;

    const ExpressionPtr& get_arg() const;

    std::string to_string() const override;

protected:
    bool equal_members(const Expression& other) const override;
};

/*
  The assignment of an expression to a fluent, like FunctionAssignment in
  f_expression.py.
*/
class FunctionAssignment {
    ExpressionPtr fluent;
    ExpressionPtr expression;

protected:
    FunctionAssignment(ExpressionPtr fluent, ExpressionPtr expression);

    ~FunctionAssignment() = default;

public:
    const ExpressionPtr& get_fluent() const;

    const ExpressionPtr& get_expression() const;

    // The name of the class in the Python translator.
    virtual std::string_view get_class_name() const = 0;

    // Formats the assignment as 'Increase fluent expression'.
    virtual std::string to_string() const;

    // Prints the class name, then the fluent and the expression.
    void dump(std::ostream& out, std::string_view indent = "  ") const;
};

// An assignment in the initial state.
class Assign final : public FunctionAssignment {
public:
    Assign(ExpressionPtr fluent, ExpressionPtr expression);

    std::string_view get_class_name() const override;

    // Formats the assignment as 'fluent := expression'.
    std::string to_string() const override;
};

// An increase of the cost or reward fluent by an action.
class Increase final : public FunctionAssignment {
public:
    Increase(ExpressionPtr fluent, ExpressionPtr expression);

    std::string_view get_class_name() const override;
};

} // namespace translate::pddl

#endif
