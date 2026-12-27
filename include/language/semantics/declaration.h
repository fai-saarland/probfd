#ifndef LANGUAGE_SEMANTICS_DECLARATION_H
#define LANGUAGE_SEMANTICS_DECLARATION_H

#include <memory>
#include <string>
#include <vector>

namespace language::semantics {
class DecoratedExpression;
class DecoratedLocalIdentifierExpression;
class Type;

struct Declaration {
    std::string identifier;

    explicit Declaration(std::string variable_name);

    Declaration(Declaration&& other) noexcept = default;
    Declaration& operator=(Declaration&& other) noexcept = default;
};

struct VariableDefinition : public Declaration {
    std::unique_ptr<DecoratedExpression> variable_expression;
    const Type* type;
    std::vector<DecoratedLocalIdentifierExpression*> usages;

    VariableDefinition(
        std::string variable_name,
        std::unique_ptr<DecoratedExpression> variable_expression,
        const Type& type);

    VariableDefinition(VariableDefinition&& other) noexcept;
    VariableDefinition& operator=(VariableDefinition&& other) noexcept;

    friend void swap(VariableDefinition& lhs, VariableDefinition& rhs) noexcept;
};

} // namespace language::semantics
#endif
