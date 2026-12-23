#ifndef LANGUAGE_AST_EXPRESSION_DUMPER_H
#define LANGUAGE_AST_EXPRESSION_DUMPER_H

#include "language/ast/expression_visitor.h"

#include <string>

namespace language::ast {
class FunctionCallExpression;
} // namespace language::ast

namespace language::ast {

/*
  Prints an expression to standard output as a tree, one node per line. Each
  line starts with the indentation given to the constructor, and nested
  expressions are indented further.
*/
class ExpressionDumper : public VoidExpressionVisitor {
    // The indentation of the expression that is visited.
    std::string indent;

public:
    explicit ExpressionDumper(std::string indent = "");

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

private:
    // Dumps the expression with the given indentation.
    void dump(const Expression& expression, std::string nested_indent);

    // Dumps the arguments of the call.
    void dump_arguments(const FunctionCallExpression& expression);
};

} // namespace language::ast

#endif
