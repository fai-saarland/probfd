#include "translate/pddl/f_expression.h"

#include <algorithm>
#include <format>
#include <ranges>
#include <string>
#include <string_view>
#include <typeinfo>
#include <utility>

using namespace std::string_view_literals;

namespace translate::pddl {

void Expression::dump(std::ostream& out, std::string_view indent) const
{
    out << std::format("{}{}\n", indent, to_string());
}

bool operator==(const Expression& left, const Expression& right)
{
    return typeid(left) == typeid(right) && left.equal_members(right);
}

NumericConstant::NumericConstant(common::Rational value)
    : value(value)
{
}

const common::Rational& NumericConstant::get_value() const
{
    return value;
}

std::string NumericConstant::to_string() const
{
    return std::format("NumericConstant {}", value.to_string());
}

bool NumericConstant::equal_members(const Expression& other) const
{
    return value == static_cast<const NumericConstant&>(other).value;
}

PrimitiveNumericExpression::PrimitiveNumericExpression(
    std::string symbol,
    std::vector<std::string> args)
    : symbol(std::move(symbol))
    , args(std::move(args))
{
}

const std::string& PrimitiveNumericExpression::get_symbol() const
{
    return symbol;
}

const std::vector<std::string>& PrimitiveNumericExpression::get_args() const
{
    return args;
}

std::string PrimitiveNumericExpression::to_string() const
{
    return std::format(
        "PNE {}({})",
        symbol,
        args | std::views::join_with(", "sv) | std::ranges::to<std::string>());
}

bool PrimitiveNumericExpression::equal_members(const Expression& other) const
{
    const auto& other_expression =
        static_cast<const PrimitiveNumericExpression&>(other);
    return symbol == other_expression.symbol && args == other_expression.args;
}

ArithmeticExpression::ArithmeticExpression(
    std::string operation,
    std::vector<ExpressionPtr> args)
    : operation(std::move(operation))
    , args(std::move(args))
{
}

const std::string& ArithmeticExpression::get_operation() const
{
    return operation;
}

const std::vector<ExpressionPtr>& ArithmeticExpression::get_args() const
{
    return args;
}

std::string ArithmeticExpression::to_string() const
{
    return std::format(
        "Arith {}({})",
        operation,
        args | std::views::transform([](const ExpressionPtr& arg) {
            return arg->to_string();
        }) | std::views::join_with(", "sv) |
            std::ranges::to<std::string>());
}

bool ArithmeticExpression::equal_members(const Expression& other) const
{
    const auto& other_expression =
        static_cast<const ArithmeticExpression&>(other);
    return operation == other_expression.operation &&
           std::ranges::equal(
               args,
               other_expression.args,
               [](const ExpressionPtr& left, const ExpressionPtr& right) {
                   return *left == *right;
               });
}

UnaryArithmeticExpression::UnaryArithmeticExpression(
    std::string operation,
    ExpressionPtr arg)
    : operation(std::move(operation))
    , arg(std::move(arg))
{
}

const std::string& UnaryArithmeticExpression::get_operation() const
{
    return operation;
}

const ExpressionPtr& UnaryArithmeticExpression::get_arg() const
{
    return arg;
}

std::string UnaryArithmeticExpression::to_string() const
{
    return std::format("UnaryArith {}({})", operation, arg->to_string());
}

bool UnaryArithmeticExpression::equal_members(const Expression& other) const
{
    const auto& other_expression =
        static_cast<const UnaryArithmeticExpression&>(other);
    return operation == other_expression.operation &&
           *arg == *other_expression.arg;
}

FunctionAssignment::FunctionAssignment(
    ExpressionPtr fluent,
    ExpressionPtr expression)
    : fluent(std::move(fluent))
    , expression(std::move(expression))
{
}

const ExpressionPtr& FunctionAssignment::get_fluent() const
{
    return fluent;
}

const ExpressionPtr& FunctionAssignment::get_expression() const
{
    return expression;
}

std::string FunctionAssignment::to_string() const
{
    return std::format(
        "{} {} {}",
        get_class_name(),
        fluent->to_string(),
        expression->to_string());
}

void FunctionAssignment::dump(std::ostream& out, std::string_view indent) const
{
    out << std::format("{}{}\n", indent, get_class_name());
    const std::string part_indent = std::format("{}  ", indent);
    fluent->dump(out, part_indent);
    expression->dump(out, part_indent);
}

Assign::Assign(ExpressionPtr fluent, ExpressionPtr expression)
    : FunctionAssignment(std::move(fluent), std::move(expression))
{
}

std::string_view Assign::get_class_name() const
{
    return "Assign";
}

std::string Assign::to_string() const
{
    return std::format(
        "{} := {}",
        get_fluent()->to_string(),
        get_expression()->to_string());
}

Increase::Increase(ExpressionPtr fluent, ExpressionPtr expression)
    : FunctionAssignment(std::move(fluent), std::move(expression))
{
}

std::string_view Increase::get_class_name() const
{
    return "Increase";
}

} // namespace translate::pddl
