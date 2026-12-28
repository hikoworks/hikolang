# Operator

[_id_]: id.md


## Syntax

_operator_ := _pattern-operator_ __|__ _keyword-operator_

_keyword-operator_ := [_id_]

_pattern-operator_ := Longest sequence of Pattern Syntax character sequence

## Semantics

Operators are used to create math-like expressions.

Operators are the longest sequence of Pattern Syntax characters defined by
Unicode UAX #31 (Unicode Identifier and Syntax). Excluding any characters
that are part of:
 * Brackets: `(`, `)`, `{`, `}`, `[`, `]`
 * Punctuation: `;`, `,`


