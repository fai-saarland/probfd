#ifndef LANGUAGE_AST_DECORATED_EXPRESSION_H
#define LANGUAGE_AST_DECORATED_EXPRESSION_H

#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace language::bytecode {
class Emitter;
}

namespace language::ast {
struct VariableDefinition;
} // namespace language::ast

namespace language::ast {

// The number of uses of each variable.
using VariableUses = std::unordered_map<const VariableDefinition*, std::size_t>;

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

    /// Adds the uses of the variables in this expression to the uses.
    virtual void collect_variable_uses(VariableUses&) const
    {
    }

    virtual void
    print(std::ostream& out, std::size_t indent, bool print_default_args)
        const = 0;

    /*
      The precedence of the expression, see Precedence. An operand is printed
      in parentheses if the precedence of its operator requires them, so that
      the printed expression has the structure of the expression.
    */
    virtual int get_precedence() const;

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
