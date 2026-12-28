#ifndef LANGUAGE_AST_AST_PRETTY_PRINTER_H
#define LANGUAGE_AST_AST_PRETTY_PRINTER_H

#include "language/ast/expression_visitor.h"

#include <cstddef>
#include <iosfwd>

namespace language::ast {
class FunctionCallExpression;
} // namespace language::ast

namespace language::ast {

/*
  Prints an expression in its concrete syntax, in the layout of
  semantics::DecoratedExpression::print. A let-expression prints its keywords
  on lines of their own and its definitions and its body indented by four more
  spaces. All other expressions are printed on one line. Parentheses are
  printed where they are written.

  The printing starts with the indentation given to the constructor. A
  subexpression within a line is printed without an indentation of its own,
  but the lines of a let-expression in it are indented relative to the line on
  which the let-expression starts.
*/
class AstPrettyPrinter : public VoidExpressionVisitor {
    std::ostream& out;

    // The indentation of the line of the expression that is visited.
    std::size_t indent;

    // Whether the line of the expression that is visited is already indented,
    // because the expression is printed within the line.
    bool line_is_indented = false;

public:
    explicit AstPrettyPrinter(std::ostream& out, std::size_t indent = 0);

    void visit_let(const LetExpression& expression) override;

    void visit_direct_function_call(
        const DirectFunctionCallExpression& expression) override;

    void visit_indirect_function_call(
        const IndirectFunctionCallExpression& expression) override;

    void visit_list(const ListExpression& expression) override;

    void visit_identifier(const IdentifierExpression& expression) override;

    void visit_literal(const LiteralExpression& expression) override;

    void visit_prefix(const PrefixExpression& expression) override;

    void visit_binary(const BinaryExpression& expression) override;

    void
    visit_parenthesized(const ParenthesizedExpression& expression) override;

    void visit_conditional(const ConditionalExpression& expression) override;

    void visit_using(const UsingExpression& expression) override;

    void visit_using_enum(const UsingEnumExpression& expression) override;

    void visit_lambda(const LambdaExpression& expression) override;

    void visit_convert(const ConvertExpression& expression) override;

private:
    // Prints the expression on a new line with the given indentation.
    void print(const Expression& expression, std::size_t nested_indent);

    // Prints the expression within a line with the given indentation.
    void print_inline(const Expression& expression, std::size_t nested_indent);

    // Prints the expression within the line of the expression that is visited.
    void print_inline(const Expression& expression);

    // Prints the indentation of the expression that is visited, unless the
    // line is already indented.
    void print_indent();

    // Prints the arguments of the call in parentheses.
    void print_arguments(const FunctionCallExpression& expression);
};

} // namespace language::ast

#endif
