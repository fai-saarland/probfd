#ifndef LANGUAGE_AST_DECORATED_EXPRESSION_H
#define LANGUAGE_AST_DECORATED_EXPRESSION_H

#include <memory>
#include <string>
#include <vector>

namespace language::bytecode {
class Emitter;
}

namespace language::ast {
struct VariableDefinition;
} // namespace language::ast

namespace language::ast {

class DecoratedExpression {
public:
    virtual ~DecoratedExpression() = default;

    std::vector<VariableDefinition> prune_unused_definitions();

    virtual void prune_unused_definitions(std::vector<VariableDefinition>&)
    {
    }

    /// Emits the instructions that construct the value of the expression and
    /// push it on the stack.
    virtual void emit(bytecode::Emitter& emitter) const = 0;

    virtual void
    print(std::ostream& out, std::size_t indent, bool print_default_args)
        const = 0;

    virtual void remove_variable_usages()
    {
    }

    virtual DecoratedExpression* compress()
    {
        return this;
    }
};

std::unique_ptr<DecoratedExpression>
compress(std::unique_ptr<DecoratedExpression> expr);

} // namespace language::ast
#endif
