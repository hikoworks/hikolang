# syntax-operator

[_id_]: id.md
[_integer_literal_]: integer_literal.md
[_operator_]: operator.md


## Syntax

_syntax-operator_ :=\
      `syntax` `operator` _associativity_ _precedence_ [_operator_] [_id_] `;`\
    __|__ `syntax` `operator` _associativity_ _precedence_ _keyword_ [_id_] `;`

_associativity_ := `left` __|__ `right` __|__ `prefix` __|__ `suffix`

precedence := [_integer_literal_]

_keyword_ := [_id_]


## Semantics

The `syntax operator prefix` declaration introduces a new prefix operator in the
language.

 - _associativity_ - specifies the associativity of the operator (`left`,
   `right`, `prefix`, or `suffix`).
 - [_operator_] - specifies the symbol for the operator.
 - _keyword_ - specifies the keyword for the operator.
 - _precedence_ - determines the binding strength of the operator relative to
   others. Lower precedence values bind more tightly than higher ones.
 - [_id_] provides - the name of the function implementing the operator.


