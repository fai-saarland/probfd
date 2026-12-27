#ifndef LANGUAGE_SEMANTICS_DECORATED_EXPRESSION_H
#define LANGUAGE_SEMANTICS_DECORATED_EXPRESSION_H

#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace language::bytecode {
class Emitter;
}

namespace language::semantics {
struct VariableDefinition;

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

    /*
      Prints the expression without the syntactic sugar of the concrete
      syntax: the features and enums are named by their qualified names, so
      there are no using-expressions, a call gives all arguments by their
      keywords, with the default values of the arguments that are not given,
      and a lambda states its result type. The implicit conversions are not
      printed.
    */
    virtual void print(std::ostream& out, std::size_t indent) const = 0;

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

} // namespace language::semantics
#endif
