#include "language/parser/declaration.h"

#include "language/parser/decorated_abstract_syntax_tree.h"

#include <functional>

using namespace std;

namespace language::parser {

Declaration::Declaration(std::string variable_name)
    : identifier(std::move(variable_name))
{
}

VariableDefinition::VariableDefinition(
    std::string variable_name,
    std::unique_ptr<DecoratedExpression> variable_expression)
    : Declaration(std::move(variable_name))
    , variable_expression(std::move(variable_expression))
{
}

VariableDefinition::VariableDefinition(VariableDefinition&& other) noexcept
    : Declaration(std::move(other.identifier))
    , variable_expression(std::move(other.variable_expression))
    , usages(std::move(other.usages))
    , stack_index(other.stack_index)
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
    usages = std::move(other.usages);
    stack_index = other.stack_index;

    for (DecoratedLocalIdentifierExpression* u : usages) {
        u->declaration = this;
    }

    return *this;
}

void swap(VariableDefinition& lhs, VariableDefinition& rhs) noexcept
{
    std::swap(static_cast<Declaration&>(lhs), static_cast<Declaration&>(rhs));
    std::swap(lhs.usages, rhs.usages);
    std::swap(lhs.stack_index, rhs.stack_index);
    std::swap(lhs.variable_expression, rhs.variable_expression);

    for (DecoratedLocalIdentifierExpression* u : rhs.usages) {
        u->declaration = &rhs;
    }

    for (DecoratedLocalIdentifierExpression* u : lhs.usages) {
        u->declaration = &lhs;
    }
}

} // namespace language::parser