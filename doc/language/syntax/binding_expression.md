# binding-operator

[_expression_]: expression.md


## Syntax

_binding-expression_ :=\
      `&` [_expression_]\
    __|__ `&` `move` [_expression_]\
    __|__ `&` `const` [_expression_]\
    __|__ `&&` [_expression_]\
    __|__ `*` [_expression_]


## Semantics

 * `&` - Borrow a reference, preserving the optional const-qualifier.
 * `&const` - Borrow a const-qualified reference.
 * `&move` - Explicitly borrow a move-qualified reference.
 * `&&` - Explicitly forward a reference preserving the qualifier.
 * `*` - Dereference, creating a temporary value.


