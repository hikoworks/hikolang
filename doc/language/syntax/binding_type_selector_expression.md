# binding-type-selector-expression

[_expression_]: expression.md

## Syntax

_binding-type-selector-expression_ :=\
      `*` [_expression_]\
    __|__ `&` [_expression_]\
    __|__ `&` `const` [_expression_]\
    __|__ `&` `move` [_expression_]\
    __|__ `&&` [_expression_]


## Semantics

A binding selector controls whether a type constraint selects value
representation or reference representation:

 - `T` preserves the value or reference binding of the expression.
 - `*T` selects value representation.
 - `&T` selects unqualified reference representation.
 - `&const T` selects const reference representation.
 - `&move T` selects move reference representation.
 - `&&T` selects forwarding or move-reference representation.

