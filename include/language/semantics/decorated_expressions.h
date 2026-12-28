#ifndef LANGUAGE_SEMANTICS_DECORATED_EXPRESSIONS_H
#define LANGUAGE_SEMANTICS_DECORATED_EXPRESSIONS_H

#include "language/bytecode/program.h"
#include "language/semantics/conversion.h"
#include "language/semantics/decorated_expression.h"
#include "language/semantics/type_registry.h"

#include "language/token.h"

#include <list>
#include <memory>
#include <string>
#include <vector>

namespace language::bindings {
class Feature;
} // namespace language::bindings

namespace language::semantics {
class EnumType;
class LambdaType;
class Type;
struct Declaration;

class DecoratedLetExpression : public DecoratedExpression {
    std::list<VariableDefinition> decorated_variable_definitions;
    std::unique_ptr<DecoratedExpression> nested_value;

public:
    DecoratedLetExpression(
        std::list<VariableDefinition> decorated_variable_definitions,
        std::unique_ptr<DecoratedExpression> nested_value);

    void
    prune_unused_definitions(std::vector<VariableDefinition>& defs) override;

    void emit(bytecode::Emitter& emitter) const override;

    void collect_variable_uses(VariableUses& uses) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;

    void print_as_operand(std::ostream& out, std::size_t indent) const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

/*
  The value of an argument of a call, which is the value that is given for it
  or its default value.
*/
struct FunctionArgument {
    std::unique_ptr<DecoratedExpression> value;

    explicit FunctionArgument(std::unique_ptr<DecoratedExpression> value);

    DecoratedExpression& get_value();

    const DecoratedExpression& get_value() const;
};

class DecoratedFunctionCallExpression : public DecoratedExpression {
    std::shared_ptr<const bindings::Feature> feature;
    std::vector<std::pair<std::string, FunctionArgument>> arguments;

public:
    DecoratedFunctionCallExpression(
        const std::shared_ptr<const bindings::Feature>& feature,
        std::vector<std::pair<std::string, FunctionArgument>>&& arguments);

    void emit(bytecode::Emitter& emitter) const override;

    void collect_variable_uses(VariableUses& uses) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

/*
  The call of a function value, whose arguments are given for all parameters
  of its function type, in their order.
*/
class DecoratedIndirectFunctionCallExpression : public DecoratedExpression {
    std::unique_ptr<DecoratedExpression> callee;
    std::vector<std::unique_ptr<DecoratedExpression>> arguments;
    const Type& result_type;

public:
    DecoratedIndirectFunctionCallExpression(
        std::unique_ptr<DecoratedExpression> callee,
        std::vector<std::unique_ptr<DecoratedExpression>>&& arguments,
        const Type& result_type);

    void emit(bytecode::Emitter& emitter) const override;

    void collect_variable_uses(VariableUses& uses) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

/*
  The name of a feature used as a value, which is the function value that
  constructs the feature.
*/
class DecoratedFeatureExpression : public DecoratedExpression {
    std::shared_ptr<const bindings::Feature> feature;

public:
    explicit DecoratedFeatureExpression(
        std::shared_ptr<const bindings::Feature> feature);

    void emit(bytecode::Emitter& emitter) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;
};

/*
  A conditional whose branches have the same type. Only the branch that the
  condition selects is evaluated.
*/
class DecoratedConditionalExpression : public DecoratedExpression {
    std::unique_ptr<DecoratedExpression> condition;
    std::unique_ptr<DecoratedExpression> then_branch;
    std::unique_ptr<DecoratedExpression> else_branch;
    const Type& type;

public:
    DecoratedConditionalExpression(
        std::unique_ptr<DecoratedExpression> condition,
        std::unique_ptr<DecoratedExpression> then_branch,
        std::unique_ptr<DecoratedExpression> else_branch,
        const Type& type);

    void emit(bytecode::Emitter& emitter) const override;

    void collect_variable_uses(VariableUses& uses) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;

    void print_as_operand(std::ostream& out, std::size_t indent) const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

class DecoratedListExpression : public DecoratedExpression {
    std::vector<std::unique_ptr<DecoratedExpression>> elements;
    const Type& type;

public:
    DecoratedListExpression(
        std::vector<std::unique_ptr<DecoratedExpression>>&& elements,
        const Type& type);

    void emit(bytecode::Emitter& emitter) const override;

    void collect_variable_uses(VariableUses& uses) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;

    const std::vector<std::unique_ptr<DecoratedExpression>>&
    get_elements() const
    {
        return elements;
    }

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

// The sign '+' or '-' applied to an int or a double.
class DecoratedUnaryExpression : public DecoratedExpression {
    TokenType op;
    bytecode::NumberType type;
    std::unique_ptr<DecoratedExpression> operand;

public:
    DecoratedUnaryExpression(
        TokenType op,
        bytecode::NumberType type,
        std::unique_ptr<DecoratedExpression> operand);

    void emit(bytecode::Emitter& emitter) const override;

    void collect_variable_uses(VariableUses& uses) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;

    void print_as_operand(std::ostream& out, std::size_t indent) const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

/*
  The arithmetic operator applied to two operands, which are both ints or both
  doubles. The result has their type.
*/
class DecoratedBinaryExpression : public DecoratedExpression {
    TokenType op;
    bytecode::NumberType type;
    std::unique_ptr<DecoratedExpression> left;
    std::unique_ptr<DecoratedExpression> right;

public:
    DecoratedBinaryExpression(
        TokenType op,
        bytecode::NumberType type,
        std::unique_ptr<DecoratedExpression> left,
        std::unique_ptr<DecoratedExpression> right);

    void emit(bytecode::Emitter& emitter) const override;

    void collect_variable_uses(VariableUses& uses) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;

    void print_as_operand(std::ostream& out, std::size_t indent) const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

class DecoratedLocalIdentifierExpression : public DecoratedExpression {
    friend VariableDefinition;

    friend void swap(VariableDefinition& lhs, VariableDefinition& rhs) noexcept;

    VariableDefinition* declaration;

public:
    explicit DecoratedLocalIdentifierExpression(
        VariableDefinition& declaration);

    void emit(bytecode::Emitter& emitter) const override;

    void collect_variable_uses(VariableUses& uses) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

class DecoratedBoolLiteralExpression : public DecoratedExpression {
    bool value;

public:
    explicit DecoratedBoolLiteralExpression(bool value);

    void emit(bytecode::Emitter& emitter) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;
};

/*
  A string literal. It holds the string without the quotation marks and the
  escapes, and prints it as a literal again.
*/
class DecoratedStringLiteralExpression : public DecoratedExpression {
    std::string value;

public:
    explicit DecoratedStringLiteralExpression(std::string value);

    void emit(bytecode::Emitter& emitter) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;
};

/*
  An int literal. The largest int represents infinity and is printed as
  'infinity'. The digits are printed without separators.
*/
class DecoratedIntLiteralExpression : public DecoratedExpression {
    int value;

public:
    explicit DecoratedIntLiteralExpression(int value);

    void emit(bytecode::Emitter& emitter) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;
};

/*
  A float literal. It is printed in the shortest form that is read as the same
  double, with a point or an exponent, and as 'infinity' if it is infinite.
*/
class DecoratedFloatLiteralExpression : public DecoratedExpression {
    double value;

public:
    explicit DecoratedFloatLiteralExpression(double value);

    void emit(bytecode::Emitter& emitter) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;
};

// An enumerator, as in E::value.
class DecoratedEnumValueExpression : public DecoratedExpression {
    const EnumType& type;
    int index;

public:
    DecoratedEnumValueExpression(const EnumType& type, int index);

    void emit(bytecode::Emitter& emitter) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;
};

/*
  The implicit conversion of a value of a basic, feature or enum type by the
  conversion function that is registered for the two types. It is printed as
  convert<To>(value), which cannot be written in an expression.
*/
class DecoratedConversionCallExpression : public DecoratedExpression {
    std::unique_ptr<DecoratedExpression> value;
    const Type& from_type;
    const Type& to_type;
    ConversionFunction function;

public:
    DecoratedConversionCallExpression(
        std::unique_ptr<DecoratedExpression> value,
        const Type& from_type,
        const Type& to_type,
        ConversionFunction function);

    void emit(bytecode::Emitter& emitter) const override;

    void collect_variable_uses(VariableUses& uses) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

/*
  The implicit conversion of a list, whose elements are converted one by one,
  or of the empty list. It is printed like a conversion call.
*/
class DecoratedListConversionExpression : public DecoratedExpression {
    std::unique_ptr<DecoratedExpression> value;
    Conversion conversion;

public:
    DecoratedListConversionExpression(
        std::unique_ptr<DecoratedExpression> value,
        Conversion conversion);

    void emit(bytecode::Emitter& emitter) const override;

    void collect_variable_uses(VariableUses& uses) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

/*
  The expression that converts the value by the conversion: the call of the
  conversion function, or the conversion of a list.
*/
std::unique_ptr<DecoratedExpression> make_conversion_expression(
    std::unique_ptr<DecoratedExpression> value,
    const Conversion& conversion);

/*
  A number with a literal suffix, as in 10_k. The literal suffix is applied to
  the number like a feature to its argument.
*/
class DecoratedLiteralSuffixExpression : public DecoratedExpression {
    std::shared_ptr<const bindings::Feature> suffix;
    std::unique_ptr<DecoratedExpression> literal;

public:
    DecoratedLiteralSuffixExpression(
        std::shared_ptr<const bindings::Feature> suffix,
        std::unique_ptr<DecoratedExpression> literal);

    void emit(bytecode::Emitter& emitter) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;
};

/*
  A lambda expression. Its parameters are variables that only its body can
  use.
*/
class DecoratedLambdaExpression : public DecoratedExpression {
    const LambdaType& type;
    std::list<VariableDefinition> parameters;
    std::unique_ptr<DecoratedExpression> body;

public:
    DecoratedLambdaExpression(
        const LambdaType& type,
        std::list<VariableDefinition> parameters,
        std::unique_ptr<DecoratedExpression> body);

    const LambdaType& get_type() const;

    const std::list<VariableDefinition>& get_parameters() const;

    const DecoratedExpression& get_body() const;

    void emit(bytecode::Emitter& emitter) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;

    void print_as_operand(std::ostream& out, std::size_t indent) const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

/*
  The call of a lambda by the name of a variable, whose arguments are given
  for all parameters of the lambda, in their order. The type of the variable
  determines the lambda.
*/
class DecoratedLambdaCallExpression : public DecoratedExpression {
    std::unique_ptr<DecoratedExpression> callee;
    const DecoratedLambdaExpression& lambda;
    std::vector<std::unique_ptr<DecoratedExpression>> arguments;

public:
    DecoratedLambdaCallExpression(
        std::unique_ptr<DecoratedExpression> callee,
        const DecoratedLambdaExpression& lambda,
        std::vector<std::unique_ptr<DecoratedExpression>> arguments);

    void emit(bytecode::Emitter& emitter) const override;

    void collect_variable_uses(VariableUses& uses) const override;

    void print_inline(std::ostream& out, std::size_t indent) const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

} // namespace language::semantics
#endif
