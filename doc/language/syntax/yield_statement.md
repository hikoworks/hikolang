# yield-statement

## Syntax

_yield-statement_ := `yield` [_expression_]__?__ `;`

[_expression_]: expression.md

## Semantics

`yield` suspends a generator function and returns the yielded value to the
generator's caller. A yield without an expression yields an empty value.
