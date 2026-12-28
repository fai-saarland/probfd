#ifndef LANGUAGE_SEMANTICS_EXPRESSION_DECORATOR_H
#define LANGUAGE_SEMANTICS_EXPRESSION_DECORATOR_H

#include <memory>

namespace language::plugins {
class Registry;
} // namespace language::plugins

namespace language::ast {
class Expression;
} // namespace language::ast

namespace language::semantics {
class DecoratedExpression;
class Type;

/*
  Checks the types of the expression and of its subexpressions, and resolves
  the function calls and variables, against the features of the registry.
  Returns the decorated expression, with conversions inserted where a value
  needs another type. Reports the errors by throwing a ContextError.
*/
std::unique_ptr<DecoratedExpression>
decorate(const ast::Expression& expression, const plugins::Registry& registry);

/*
  Decorates the expression like decorate, and also reports an error if the
  expression does not have the given type.
*/
std::unique_ptr<DecoratedExpression> decorate(
    const ast::Expression& expression,
    const plugins::Registry& registry,
    const Type& result_type);

} // namespace language::semantics

#endif
