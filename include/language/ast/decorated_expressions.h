#ifndef LANGUAGE_AST_DECORATED_EXPRESSIONS_H
#define LANGUAGE_AST_DECORATED_EXPRESSIONS_H

#include "language/ast/decorated_expression.h"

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
} // namespace language::semantics

namespace language::ast {
struct Declaration;
}

namespace language::ast {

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

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;

    int get_precedence() const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

struct FunctionArgument {
    std::unique_ptr<DecoratedExpression> value;
    bool is_default;

    FunctionArgument(
        std::unique_ptr<DecoratedExpression> value,
        bool is_default);

    DecoratedExpression& get_value();

    const DecoratedExpression& get_value() const;

    bool is_default_argument() const;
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

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;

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
    const semantics::Type& result_type;

public:
    DecoratedIndirectFunctionCallExpression(
        std::unique_ptr<DecoratedExpression> callee,
        std::vector<std::unique_ptr<DecoratedExpression>>&& arguments,
        const semantics::Type& result_type);

    void emit(bytecode::Emitter& emitter) const override;

    void collect_variable_uses(VariableUses& uses) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;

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

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;
};

/*
  A conditional whose branches have the same type. Only the branch that the
  condition selects is evaluated.
*/
class DecoratedConditionalExpression : public DecoratedExpression {
    std::unique_ptr<DecoratedExpression> condition;
    std::unique_ptr<DecoratedExpression> then_branch;
    std::unique_ptr<DecoratedExpression> else_branch;
    const semantics::Type& type;

public:
    DecoratedConditionalExpression(
        std::unique_ptr<DecoratedExpression> condition,
        std::unique_ptr<DecoratedExpression> then_branch,
        std::unique_ptr<DecoratedExpression> else_branch,
        const semantics::Type& type);

    void emit(bytecode::Emitter& emitter) const override;

    void collect_variable_uses(VariableUses& uses) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;

    int get_precedence() const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

class DecoratedListExpression : public DecoratedExpression {
    std::vector<std::unique_ptr<DecoratedExpression>> elements;
    const semantics::Type& type;

public:
    DecoratedListExpression(
        std::vector<std::unique_ptr<DecoratedExpression>>&& elements,
        const semantics::Type& type);

    void emit(bytecode::Emitter& emitter) const override;

    void collect_variable_uses(VariableUses& uses) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;

    const std::vector<std::unique_ptr<DecoratedExpression>>&
    get_elements() const
    {
        return elements;
    }

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

class DecoratedUnaryExpression : public DecoratedExpression {
    Token token;
    std::unique_ptr<DecoratedExpression> operand;

public:
    explicit DecoratedUnaryExpression(
        Token token,
        std::unique_ptr<DecoratedExpression> operand);

    void emit(bytecode::Emitter& emitter) const override;

    void collect_variable_uses(VariableUses& uses) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;

    int get_precedence() const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

/*
  The arithmetic operator applied to two operands, which are both ints or both
  doubles. The result has their type.
*/
class DecoratedBinaryExpression : public DecoratedExpression {
    Token token;
    std::unique_ptr<DecoratedExpression> left;
    std::unique_ptr<DecoratedExpression> right;

public:
    DecoratedBinaryExpression(
        Token token,
        std::unique_ptr<DecoratedExpression> left,
        std::unique_ptr<DecoratedExpression> right);

    void emit(bytecode::Emitter& emitter) const override;

    void collect_variable_uses(VariableUses& uses) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;

    int get_precedence() const override;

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

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

class DecoratedBoolLiteralExpression : public DecoratedExpression {
    bool value;

public:
    explicit DecoratedBoolLiteralExpression(bool value);

    void emit(bytecode::Emitter& emitter) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;
};

class DecoratedStringLiteralExpression : public DecoratedExpression {
    std::string value;

public:
    explicit DecoratedStringLiteralExpression(std::string value);

    void emit(bytecode::Emitter& emitter) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;
};

class DecoratedIntLiteralExpression : public DecoratedExpression {
    std::string value;

public:
    explicit DecoratedIntLiteralExpression(std::string value);

    void emit(bytecode::Emitter& emitter) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;
};

class DecoratedFloatLiteralExpression : public DecoratedExpression {
    std::string value;

public:
    explicit DecoratedFloatLiteralExpression(std::string value);

    void emit(bytecode::Emitter& emitter) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;
};

// An enumerator, as in E::value.
class DecoratedEnumValueExpression : public DecoratedExpression {
    const semantics::EnumType& type;
    int index;

public:
    DecoratedEnumValueExpression(const semantics::EnumType& type, int index);

    void emit(bytecode::Emitter& emitter) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;
};

class DecoratedConvertExpression : public DecoratedExpression {
    std::unique_ptr<DecoratedExpression> value;
    const semantics::Type& from_type;
    const semantics::Type& to_type;

public:
    DecoratedConvertExpression(
        std::unique_ptr<DecoratedExpression> value,
        const semantics::Type& from_type,
        const semantics::Type& to_type);

    void emit(bytecode::Emitter& emitter) const override;

    void collect_variable_uses(VariableUses& uses) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;

    int get_precedence() const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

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

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;
};

/*
  A lambda expression. Its parameters are variables that only its body can
  use.
*/
class DecoratedLambdaExpression : public DecoratedExpression {
    const semantics::LambdaType& type;
    std::list<VariableDefinition> parameters;
    std::unique_ptr<DecoratedExpression> body;

public:
    DecoratedLambdaExpression(
        const semantics::LambdaType& type,
        std::list<VariableDefinition> parameters,
        std::unique_ptr<DecoratedExpression> body);

    const semantics::LambdaType& get_type() const;

    const std::list<VariableDefinition>& get_parameters() const;

    const DecoratedExpression& get_body() const;

    void emit(bytecode::Emitter& emitter) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;

    int get_precedence() const override;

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

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

} // namespace language::ast
#endif
