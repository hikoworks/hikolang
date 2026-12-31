# type-specifier

[_expression_]: expression.md


## Syntax

_type-specifier_ := [_type-operator_] [_expression_]


## Semantics

For the [_type-operator_] being `:~+`, `:~!` & `:~?` the value is converted to
the [_expression_].

For the [_type-operator_] being `:+`, `:!`, `:?` & `:` the value is checked
if it can be converted to the [_expression_], but it retains the type
of the passed in value.

For the [_type-operator_] being `<-` it infers both the binding and type.
