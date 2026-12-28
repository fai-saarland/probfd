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
      and a lambda states its result type. The implicit conversions, which
      cannot be written, are printed as convert<To>(value).

      The operands of the operators are printed with print_as_operand, so
      that no precedences are needed to read the expression.

      The expression is printed with the given indentation. The lines that a
      let-expression adds, also one within a line, are indented relative to
      the line on which it starts.
    */
    void print(std::ostream& out, std::size_t indent) const;

    /*
      Prints the expression on a line that already has its indentation, which
      is indent, without indenting it again.
    */
    virtual void print_inline(std::ostream& out, std::size_t indent) const = 0;

    /*
      Prints the expression as the operand of an operator, like print_inline.
      An operator expression is enclosed in parentheses, and so is a let-, if-
      or lambda-expression, which extends as far to the right as possible.
    */
    virtual void print_as_operand(std::ostream& out, std::size_t indent) const;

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
