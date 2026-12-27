#ifndef LANGUAGE_SEMANTICS_EXPRESSION_DECORATOR_H
#define LANGUAGE_SEMANTICS_EXPRESSION_DECORATOR_H

#include <memory>

namespace language::plugins {
class RawRegistry;
} // namespace language::plugins

namespace language::ast {
class DecoratedExpression;
class Expression;
} // namespace language::ast

namespace language::semantics {

/*
  Checks the types of the expression and of its subexpressions, and resolves
  the function calls and variables, against the features of the registry.
  Returns the decorated expression, with conversions inserted where a value
  needs another type. Reports the errors by throwing a ContextError.
*/
std::unique_ptr<ast::DecoratedExpression> decorate(
    const ast::Expression& expression,
    const plugins::RawRegistry& raw_registry);

} // namespace language::semantics

#endif
