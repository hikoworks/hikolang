# syntax-operator

[_id_]: id.md
[_integer-literal_]: integer_literal.md
[_operator_]: operator.md


## Syntax

_syntax-operator_ :=\
      `syntax` `operator` _associativity_ _precedence_ [_operator_] [_id_] `;`\
    __|__ `syntax` `operator` _associativity_ _precedence_ _keyword_ [_id_] `;`

_associativity_ := `left` __|__ `right` __|__ `prefix` __|__ `suffix`

_precedence_ := [_integer-literal_]

_keyword_ := [_id_]


## Semantics

A `syntax operator` declaration introduces an operator for subsequent
expressions in the same file. It is processed during parsing and does not
become an AST declaration.

 - _associativity_ - specifies the associativity of the operator (`left`,
   `right`, `prefix`, or `suffix`).
 - [_operator_] - specifies the symbol for the operator.
 - _keyword_ - specifies the keyword for the operator.
 - _precedence_ - determines the binding strength of the operator relative to
   others. Lower precedence values bind more tightly than higher ones.
 - [_id_] provides - the name of the function implementing the operator.

Prefix, suffix, and binary uses of the same symbol may be declared separately.
Two declarations for the same symbol and kind are an error. When both suffix and
binary interpretations are possible, the form with the lower precedence value
is used; equal precedence is an error.

