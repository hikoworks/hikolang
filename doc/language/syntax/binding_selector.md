# binding-selector

## Syntax

_binding-selector_ :=
  `T`
  __|__ `*` [_type-expression_]
  __|__ `&` [_type-expression_]
  __|__ `&&` [_type-expression_]

[_type-expression_]: type_expression.md

## Semantics

A binding selector controls whether a type constraint selects value
representation or reference representation:

 - `T` preserves the value or reference binding of the expression.
 - `*T` selects value representation.
 - `&T` selects unqualified reference representation.
 - `&&T` selects forwarding or move-reference representation.

The optional `const` and `move` qualifications may further restrict or expose
access through the selected binding.
