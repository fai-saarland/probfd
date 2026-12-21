#ifndef LANGUAGE_AST_EXPRESSION_H
#define LANGUAGE_AST_EXPRESSION_H

#include <concepts>
#include <memory>
#include <type_traits>

namespace language::ast {
class ExpressionVisitor;
class VoidExpressionVisitor;
} // namespace language::ast

namespace language::ast {

/*
  The result types of a ReturningExpressionVisitor: references, and
  move-constructible object types that are not arrays. Use
  VoidExpressionVisitor for operations without a result.
*/
template <typename R>
concept ExpressionVisitResult =
    std::is_reference_v<R> ||
    (std::is_object_v<R> && !std::is_array_v<R> && std::move_constructible<R>);

template <typename Derived, ExpressionVisitResult R>
class ReturningExpressionVisitor;

class Expression {
public:
    virtual ~Expression() = default;

    /*
      Visits this expression with the visitor and returns the visitor's
      result. Defined in language/ast/expression_visitor.h.
    */
    template <typename Derived, ExpressionVisitResult R>
    R accept(ReturningExpressionVisitor<Derived, R>& visitor) const;

    /*
      Visits this expression with the visitor. Defined in
      language/ast/expression_visitor.h.
    */
    void accept(VoidExpressionVisitor& visitor) const;

private:
    /*
      Calls the visit function of the visitor for the dynamic type of this
      expression, which constructs the result in the storage that result
      points to.
    */
    virtual void do_accept(ExpressionVisitor& visitor, void* result) const = 0;

    /*
      Calls the visit function of the visitor for the dynamic type of this
      expression.
    */
    virtual void do_accept(VoidExpressionVisitor& visitor) const = 0;
};

} // namespace language::ast
#endif
