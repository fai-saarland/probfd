#include "language/semantics/declaration.h"

#include "language/semantics/decorated_expressions.h"

#include <functional>

using namespace std;

namespace language::semantics {

Declaration::Declaration(std::string variable_name)
    : identifier(std::move(variable_name))
{
}

VariableDefinition::VariableDefinition(
    std::string variable_name,
    std::unique_ptr<DecoratedExpression> variable_expression,
    const Type& type)
    : Declaration(std::move(variable_name))
    , variable_expression(std::move(variable_expression))
    , type(&type)
{
}

VariableDefinition::VariableDefinition(VariableDefinition&& other) noexcept
    : Declaration(std::move(other.identifier))
    , variable_expression(std::move(other.variable_expression))
    , type(other.type)
    , usages(std::move(other.usages))
{
    for (DecoratedLocalIdentifierExpression* u : usages) {
        u->declaration = this;
    }
}

VariableDefinition&
VariableDefinition::operator=(VariableDefinition&& other) noexcept
{
    Declaration::operator=(std::move(other));
    variable_expression = std::move(other.variable_expression);
    type = other.type;
    usages = std::move(other.usages);

    for (DecoratedLocalIdentifierExpression* u : usages) {
        u->declaration = this;
    }

    return *this;
}

void swap(VariableDefinition& lhs, VariableDefinition& rhs) noexcept
{
    std::swap(static_cast<Declaration&>(lhs), static_cast<Declaration&>(rhs));
    std::swap(lhs.usages, rhs.usages);
    std::swap(lhs.variable_expression, rhs.variable_expression);
    std::swap(lhs.type, rhs.type);

    for (DecoratedLocalIdentifierExpression* u : rhs.usages) {
        u->declaration = &rhs;
    }

    for (DecoratedLocalIdentifierExpression* u : lhs.usages) {
        u->declaration = &lhs;
    }
}

} // namespace language::semantics