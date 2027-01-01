# syntax-directive

[_syntax-effect_]: syntax_effect.md
[_syntax-operator_]: syntax_operator.md
[_syntax-signal_]: syntax_signal.md
[_syntax-metatype_]: syntax_metatype.md
[_syntax-unit_]: syntax_unit.md

## Syntax

_syntax-directive_ :=\
      [_syntax-effect_]\
    __|__ [_syntax-operator_]\
    __|__ [_syntax-signal_]\
    __|__ [_syntax-metatype_]\
    __|__ [_syntax-unit_]


## Semantics

A syntax-directive specifies a modification to the syntax of the language. It
can introduce new effects, operators, signals, or units. Each type of syntax
modification has its own semantics and may affect how subsequent code is parsed
and evaluated.

Each syntax directive takes effect immediately and influences the parsing and
evaluation of the code that follows it.

Syntax directives are only valid at the top level of a program or module and
cannot be nested within other constructs.

