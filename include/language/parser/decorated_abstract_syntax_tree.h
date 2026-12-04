#ifndef LANGUAGE_PARSER_DECORATED_ABSTRACT_SYNTAX_TREE_H
#define LANGUAGE_PARSER_DECORATED_ABSTRACT_SYNTAX_TREE_H

#include "language/parser/decorated_expression.h"
#include "language/parser/token.h"

#include <any>
#include <list>
#include <memory>
#include <string>
#include <vector>

namespace language::plugins {
class Feature;
class Type;
} // namespace language::plugins

namespace language::parser {
struct Declaration;
}

namespace language::parser {

class DecoratedLetExpression : public DecoratedExpression {
    std::list<VariableDefinition> decorated_variable_definitions;
    std::unique_ptr<DecoratedExpression> nested_value;

public:
    DecoratedLetExpression(
        std::list<VariableDefinition> decorated_variable_definitions,
        std::unique_ptr<DecoratedExpression> nested_value);

    void
    prune_unused_definitions(std::vector<VariableDefinition>& defs) override;

    std::any construct(ConstructContext& context) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;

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
    std::shared_ptr<const plugins::Feature> feature;
    std::vector<std::pair<std::string, FunctionArgument>> arguments;
    std::string unparsed_config;

public:
    DecoratedFunctionCallExpression(
        const std::shared_ptr<const plugins::Feature>& feature,
        std::vector<std::pair<std::string, FunctionArgument>>&& arguments,
        std::string unparsed_config);

    std::any construct(ConstructContext& context) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

class DecoratedListExpression : public DecoratedExpression {
    std::vector<std::unique_ptr<DecoratedExpression>> elements;

public:
    explicit DecoratedListExpression(
        std::vector<std::unique_ptr<DecoratedExpression>>&& elements);

    std::any construct(ConstructContext& context) const override;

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

    std::any construct(ConstructContext& context) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;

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

    std::any construct(ConstructContext& context) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

class DecoratedBoolLiteralExpression : public DecoratedExpression {
    bool value;

public:
    explicit DecoratedBoolLiteralExpression(bool value);

    std::any construct(ConstructContext& context) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;
};

class DecoratedStringLiteralExpression : public DecoratedExpression {
    std::string value;

public:
    explicit DecoratedStringLiteralExpression(std::string value);

    std::any construct(ConstructContext& context) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;
};

class DecoratedIntLiteralExpression : public DecoratedExpression {
    std::string value;

public:
    explicit DecoratedIntLiteralExpression(std::string value);

    std::any construct(ConstructContext& context) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;
};

class DecoratedFloatLiteralExpression : public DecoratedExpression {
    std::string value;

public:
    explicit DecoratedFloatLiteralExpression(std::string value);

    std::any construct(ConstructContext& context) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;
};

class DecoratedSymbolExpression : public DecoratedExpression {
    std::string value;

public:
    explicit DecoratedSymbolExpression(std::string value);

    std::any construct(ConstructContext& context) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;
};

class DecoratedConvertExpression : public DecoratedExpression {
    std::unique_ptr<DecoratedExpression> value;
    const plugins::Type& from_type;
    const plugins::Type& to_type;

public:
    DecoratedConvertExpression(
        std::unique_ptr<DecoratedExpression> value,
        const plugins::Type& from_type,
        const plugins::Type& to_type);

    std::any construct(ConstructContext& context) const override;

    void print(std::ostream& out, std::size_t indent, bool print_default_args)
        const override;

    void remove_variable_usages() override;

    DecoratedExpression* compress() override;
};

} // namespace language::parser
#endif
