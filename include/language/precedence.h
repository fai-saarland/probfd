#ifndef LANGUAGE_PRECEDENCE_H
#define LANGUAGE_PRECEDENCE_H

namespace language {

/*
  The precedences of the expressions, from the lowest to the highest. As in
  C++, '*', '/' and '%' bind more strongly than '+' and '-', and a sign binds
  more strongly than all of them. A
  let-, if- or lambda-expression extends as far to the right as possible, so
  it has the lowest precedence, and an expression that no operator splits, like
  a call, has the highest.
*/
enum Precedence : int {
    LOWEST = 0,
    SUM = 5,
    PRODUCT = 6,
    PREFIX = 7,
    CALL = 8
};

} // namespace language

#endif
