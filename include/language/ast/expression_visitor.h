#ifndef LANGUAGE_AST_EXPRESSION_VISITOR_H
#define LANGUAGE_AST_EXPRESSION_VISITOR_H

#include "language/ast/expression.h"

#include <cstddef>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

namespace language::ast {
class ConditionalExpression;
class UsingExpression;
class UsingEnumExpression;
class LambdaExpression;
class ConvertExpression;
class DirectFunctionCallExpression;
class IdentifierExpression;
class IndirectFunctionCallExpression;
class LetExpression;
class ListExpression;
class LiteralExpression;
class ParenthesizedExpression;
class PrefixExpression;
class BinaryExpression;
} // namespace language::ast

namespace language::ast {

/*
  Base class of the visitors that compute a value for an expression.

  Virtual functions cannot be templates, so the visit functions of this class
  pass the result through an untyped pointer to the storage for it. Implement
  an operation by deriving from ReturningExpressionVisitor<Derived, R>, which
  hides the pointer and calls typed visit functions of the derived class;
  operations without a result derive from VoidExpressionVisitor instead.
*/
class ExpressionVisitor {
public:
    virtual ~ExpressionVisitor() = default;

    /*
      Visits the expression and constructs the result in the storage that
      result points to.
    */
    virtual void visit(const LetExpression& expression, void* result) = 0;

    virtual void
    visit(const DirectFunctionCallExpression& expression, void* result) = 0;

    virtual void
    visit(const IndirectFunctionCallExpression& expression, void* result) = 0;

    virtual void visit(const ListExpression& expression, void* result) = 0;

    virtual void
    visit(const IdentifierExpression& expression, void* result) = 0;

    virtual void visit(const LiteralExpression& expression, void* result) = 0;

    virtual void visit(const PrefixExpression& expression, void* result) = 0;

    virtual void visit(const BinaryExpression& expression, void* result) = 0;

    virtual void
    visit(const ParenthesizedExpression& expression, void* result) = 0;

    virtual void
    visit(const ConditionalExpression& expression, void* result) = 0;

    virtual void visit(const UsingExpression& expression, void* result) = 0;

    virtual void visit(const UsingEnumExpression& expression, void* result) = 0;

    virtual void visit(const LambdaExpression& expression, void* result) = 0;

    virtual void visit(const ConvertExpression& expression, void* result) = 0;
};

/*
  A visitor that computes a value of type R for an expression.

  A visitor derives from this class with itself as Derived (CRTP) and defines
  the functions

    R visit_let(const LetExpression&);
    R visit_direct_function_call(const DirectFunctionCallExpression&);
    R visit_indirect_function_call(const IndirectFunctionCallExpression&);
    R visit_list(const ListExpression&);
    R visit_identifier(const IdentifierExpression&);
    R visit_literal(const LiteralExpression&);
    R visit_prefix(const PrefixExpression&);
    R visit_binary(const BinaryExpression&);
    R visit_parenthesized(const ParenthesizedExpression&);
    R visit_conditional(const ConditionalExpression&);
    R visit_using(const UsingExpression&);
    R visit_using_enum(const UsingEnumExpression&);
    R visit_lambda(const LambdaExpression&);
    R visit_convert(const ConvertExpression&);

  as public members (or makes this class a friend). They are called without a
  virtual call, so the only virtual call per visited expression is the double
  dispatch through Expression::do_accept. A missing function is a compile
  error. Visit an expression, also a subexpression from within a visit_*
  function, with operator() or with Expression::accept.

  The result is constructed in an aligned byte buffer by placement new and
  then moved out of it, so R does not need to be default-constructible, only
  move-constructible. R can also be an lvalue or rvalue reference; then the
  buffer holds a pointer to the referenced object. See ExpressionVisitResult
  for the allowed result types.
*/
template <typename Derived, ExpressionVisitResult R>
class ReturningExpressionVisitor : public ExpressionVisitor {
    friend class Expression;

    // The type of the object in the buffer: R itself, or a pointer for a
    // reference.
    using Stored = std::conditional_t<
        std::is_reference_v<R>,
        std::add_pointer_t<std::remove_reference_t<R>>,
        R>;

public:
    R operator()(const Expression& expression)
    {
        return expression.accept(*this);
    }

private:
    Derived& derived()
    {
        return static_cast<Derived&>(*this);
    }

    /*
      For a reference R, R&& collapses to R, so value refers to the object the
      visit function returned a reference to.
    */
    static void store(void* result, R&& value)
    {
        if constexpr (std::is_reference_v<R>) {
            ::new (result) Stored(std::addressof(value));
        } else {
            ::new (result) Stored(std::move(value));
        }
    }

    void visit(const LetExpression& expression, void* result) final
    {
        store(result, derived().visit_let(expression));
    }

    void
    visit(const DirectFunctionCallExpression& expression, void* result) final
    {
        store(result, derived().visit_direct_function_call(expression));
    }

    void
    visit(const IndirectFunctionCallExpression& expression, void* result) final
    {
        store(result, derived().visit_indirect_function_call(expression));
    }

    void visit(const ListExpression& expression, void* result) final
    {
        store(result, derived().visit_list(expression));
    }

    void visit(const IdentifierExpression& expression, void* result) final
    {
        store(result, derived().visit_identifier(expression));
    }

    void visit(const LiteralExpression& expression, void* result) final
    {
        store(result, derived().visit_literal(expression));
    }

    void visit(const PrefixExpression& expression, void* result) final
    {
        store(result, derived().visit_prefix(expression));
    }

    void visit(const BinaryExpression& expression, void* result) final
    {
        store(result, derived().visit_binary(expression));
    }

    void visit(const ParenthesizedExpression& expression, void* result) final
    {
        store(result, derived().visit_parenthesized(expression));
    }

    void visit(const ConditionalExpression& expression, void* result) final
    {
        store(result, derived().visit_conditional(expression));
    }

    void visit(const UsingExpression& expression, void* result) final
    {
        store(result, derived().visit_using(expression));
    }

    void visit(const UsingEnumExpression& expression, void* result) final
    {
        store(result, derived().visit_using_enum(expression));
    }

    void visit(const LambdaExpression& expression, void* result) final
    {
        store(result, derived().visit_lambda(expression));
    }

    void visit(const ConvertExpression& expression, void* result) final
    {
        store(result, derived().visit_convert(expression));
    }
};

/*
  A visitor for operations on expressions without a result.

  Derived classes implement the visit_* functions. Visit an expression, also a
  subexpression from within a visit_* function, with operator().
*/
class VoidExpressionVisitor {
public:
    virtual ~VoidExpressionVisitor() = default;

    void operator()(const Expression& expression)
    {
        expression.accept(*this);
    }

    virtual void visit_let(const LetExpression& expression) = 0;

    virtual void visit_direct_function_call(
        const DirectFunctionCallExpression& expression) = 0;

    virtual void visit_indirect_function_call(
        const IndirectFunctionCallExpression& expression) = 0;

    virtual void visit_list(const ListExpression& expression) = 0;

    virtual void visit_identifier(const IdentifierExpression& expression) = 0;

    virtual void visit_literal(const LiteralExpression& expression) = 0;

    virtual void visit_prefix(const PrefixExpression& expression) = 0;

    virtual void visit_binary(const BinaryExpression& expression) = 0;

    virtual void
    visit_parenthesized(const ParenthesizedExpression& expression) = 0;

    virtual void visit_conditional(const ConditionalExpression& expression) = 0;

    virtual void visit_using(const UsingExpression& expression) = 0;

    virtual void visit_using_enum(const UsingEnumExpression& expression) = 0;

    virtual void visit_lambda(const LambdaExpression& expression) = 0;

    virtual void visit_convert(const ConvertExpression& expression) = 0;
};

template <typename Derived, ExpressionVisitResult R>
R Expression::accept(ReturningExpressionVisitor<Derived, R>& visitor) const
{
    using Stored = typename ReturningExpressionVisitor<Derived, R>::Stored;

    alignas(Stored) std::byte storage[sizeof(Stored)];
    do_accept(visitor, storage);

    // The visit function has constructed the result in the storage.
    Stored* const stored = std::launder(reinterpret_cast<Stored*>(storage));

    if constexpr (std::is_reference_v<R>) {
        // Pointers are trivially destructible, so nothing is destroyed.
        return static_cast<R>(**stored);
    } else {
        struct Destroyer {
            Stored* object;

            ~Destroyer()
            {
                std::destroy_at(object);
            }
        } destroyer{stored};

        return std::move(*stored);
    }
}

inline void Expression::accept(VoidExpressionVisitor& visitor) const
{
    do_accept(visitor);
}

} // namespace language::ast

#endif
