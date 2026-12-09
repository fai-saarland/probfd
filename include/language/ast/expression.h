#ifndef LANGUAGE_AST_EXPRESSION_H
#define LANGUAGE_AST_EXPRESSION_H

#include "language/plugins/raw_registry.h"

#include <memory>
#include <string>

namespace language::plugins {
class Type;
} // namespace language::plugins

namespace language::ast {
class DecoratedExpression;
class DecorateContext;
} // namespace language::ast

namespace language::ast {

struct TypedDecoratedExpressionPtr {
    std::unique_ptr<DecoratedExpression> expression;
    const plugins::Type* type;
};

class Expression {
public:
    virtual ~Expression() = default;

    std::unique_ptr<DecoratedExpression>
    decorate(const plugins::RawRegistry& raw_registry) const;

    virtual TypedDecoratedExpressionPtr
    decorate(DecorateContext& context) const = 0;

    virtual void dump(std::string indent) const = 0;
};

} // namespace language::parser
#endif
