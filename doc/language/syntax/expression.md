# Expression

[_attribute_]: attribute.md
[_binding-expression_]: binding_expression.md
[_binding-type-selector-expression_]: binding_type_selector_expression.md
[_code-block_]: code_block.md
[_conversion-expression_]: conversion_expression.md
[_id_]: id.md
[_float-literal_]: float_literal.md
[_integer-literal_]: integer_literal.md
[_string-literal_]: string_literal.md
[_tuple-literal_]: tuple_literal.md
[_unit-expression_]: unit_expression.md
[_if-control-expression_]: if_control_expression.md
[_while-control-expression_]: while_control_expression.md
[_iterator-for-control-expression_]: iterator_for_control_expression.md
[_ranged-for-control-expression_]: ranged_for_control_expression.md
[_switch-control-expression_]: switch_control_expression.md
[_await-operator_]: await_operator.md
[_catch-operator_]: catch_operator.md
[_call-operator_]: call_operator.md
[_empty-operator_]: empty_operator.md
[_error-list_]: error_list.md
[_index-operator_]: index_operator.md
[_member-access_]: member_access.md
[_namespace-traversal-operator_]: namespace_traversal_operator.md
[_type-operator_]: type_operator.md
[_shortcut-operator_]: shortcut_operator.md
[_try-expression_]: try_expression.md
[_try-control-expression_]: try_control_expression.md
[_function-definition_]: function_definition.md
[_type-member-access_]: type_member_access.md
[_variable-definition_]: variable_definition.md
[_operator_]: operator.md
[_superscript-integer-literal_]: superscript_integer_literal.md
[_logical-operator_]: logical_operator.md

## Syntax

_expression_ :=\
      [_primary-expression_]\
    __|__ [_prefix-expression_]\
    __|__ [_suffix-expression_]\
    __|__ [_binary-expression_]

_primary-expression_ :=\
      `(` _expression_ `)`\
    __|__ [_code-block_]\
    __|__ [_integer-literal_]\
    __|__ [_float-literal_]\
    __|__ [_string-literal_]\
    __|__ [_tuple-literal_]\
    __|__ [_id_]\
    __|__ [_function-definition_]\
    __|__ [_try-control-expression_]\
    __|__ [_if-control-expression_]\
    __|__ [_iterator-for-control-expression_]\
    __|__ [_ranged-for-control-expression_]\
    __|__ [_while-control-expression_]\
    __|__ [_switch-control-expression_]

_prefix-expression_ :=\
      [_operator_] [_expression_]\
   __|__ [_binding-expression_]\
   __|__ [_binding-type-selector-expression_]\
   __|__ [_logical-operator_]\
   __|__ [_try-expression_]\
   __|__ [_await-operator_]\


_suffix-expression_ :=\
      [_expression_] [_operator_]\
    __|__ [_call-operator_]\
    __|__ [_index-operator_]\
    __|__ [_member-access_]\
    __|__ [_type-member-access_]\
    __|__ [_namespace-traversal-operator_]\
    

_binary-expression_ :=\
      [_expression_] [_operator_] [_expression_]\
    __|__ [_variable-definition_]\
    __|__ [_logical-operator_]\
    __|__ [_catch-operator_]\
    __|__ [_conversion-expression_]\



## Semantics

These productions describe expression structure only. Operator precedence and
associativity are configured separately through syntax directives and do not
belong in these productions.



## Standard Operators

 * `a`: Left hand side value.
 * `b`: Right hand side value.
 * `r`: Right hand side reference
 * `s`: [_superscript-integer-literal_]
 * `T`: type [_expression_]
 * `E`: [_error-list_]
 * `U`: [_unit-expression_]
 * `@A`: [_attribute_]
 * `{B}`: [_code-block_]


  Operator       | Precedence | Function                       | Description
 :-------------- |:---------- |:------------------------------ |:----------
  `.<name>`      |     0 R    |                                | [_namespace-traversal-operator_]
  `a++`          |  1000 L    | `__post_increment__(a)`        |
  `a--`          |  1000 L    | `__post_decrement__(a)`        |
  `a(...)`       |  1000 L    |                                | [_call-operator_]
  `a(...){B}`    |  1000 L    |                                | [_call-operator_] with lambda
  `a[...]`       |  1000 L    |                                | [_index-operator_]
  `a[...]{B}`    |  1000 L    |                                | [_index-operator_] with lambda
  `a.<name>`     |  1000 L    |                                | [_member-access_]
  `a::<name>`    |  1000 L    |                                | [_type-member-access_]
  `@A b`         |  2000 R    |                                | [_attribute_]
  `++b`          |  2000 R    | `__increment__(a)`             |
  `--b`          |  2000 R    | `__decrement__(a)`             |
  `+b`           |  2000 R    | `__pos__(a)`                   |
  `-b`           |  2000 R    | `__neg__(a)`                   |
  `~b`           |  2000 R    | `__inv__(a)`                   |
  `not b`        |  2000 R    | `__not__(a)`                   | [_logical-operator_]
  `await b`      |  2000 R    |                                | [_await-operator_]
  `try b`        |  2000 R    |                                | [_try-expression_]
  `&b`           |  2000 R    |                                | [_binding-expression_]
  `&move b`      |  2000 R    |                                | [_binding-expression_]
  `&const b`     |  2000 R    |                                | [_binding-expression_]
  `&&b`          |  2000 R    |                                | [_binding-expression_]
  `*b`           |  2000 R    |                                | [_binding-expression_]
  `a #U`         |  3000 L    |                                | [_unit-expression_]
  `T #U`         |  3000 L    |                                | [_unit-expression_]
  `a #~U`        |  3000 L    |                                | [_unit-expression_]
  `T #~U`        |  3000 L    |                                | [_unit-expression_]
  `a ** b`       |  3500 L    | `__pow__(a, b)`                |
  `a s`          |  3500 L    | `__pow__(a, s)`                | [_superscript-integer-literal_]
  `a * b`        |  4000 L    | `__mul__(a, b)`                |
  `a / b`        |  4000 L    | `__div__(a, b)`                |
  `a % b`        |  4000 L    | `__rem__(a, b)`                |
  `a &* b`       |  4000 L    | `__mod_mul__(a, b)`            |
  `a &/ b`       |  4000 L    | `__mod_div__(a, b)`            |
  `a + b`        |  5000 L    | `__add__(a, b)`                |
  `a - b`        |  5000 L    | `__sub__(a, b)`                |
  `a &+ b`       |  5000 L    | `__mod_add__(a, b)`            |
  `a &- b`       |  5000 L    | `__mod_sub__(a, b)`            |
  `a << b`       |  6000 L    | `__sal__(a, b)`                |
  `a >> b`       |  6000 L    | `__sar__(a, b)`                |
  `a &>> b`      |  6000 L    | `__slr__(a, b)`                |
  `a ... b`      |  7000 L    | `__closed_interval__(a, b)`    |
  `a ..< b`      |  7000 L    | `__half_open_interval__(a, b)` |
  `a <=> b`      |  8000 L    | `__cmp__(a, b)`                |
  `a < b`        |  9000 L    | `__lt__(a, b)`                 |
  `a > b`        |  9000 L    | `__gt__(a, b)`                 |
  `a <= b`       |  9000 L    | `__le__(a, b)`                 |
  `a >= b`       |  9000 L    | `__ge__(a, b)`                 |
  `a == b`       | 10000 L    | `__eq__(a, b)`                 |
  `a != b`       | 10000 L    | `__ne__(a, b)`                 |
  `a in b`       | 10000 L    | `__in__(a, b)`                 |
  `a not in b`   | 10000 L    | `__not_in__(a, b)`             |
  `a & b`        | 11000 L    | `__bit_and__(a, b)`            |
  `a ^ b`        | 12000 L    | `__bit_xor__(a, b)`            |
  `a \| b`       | 13000 L    | `__bit_or__(a, b)`             |
  `a and b`      | 14000 L    |                                | [_logical-operator_]
  `a or b`       | 15000 L    |                                | [_logical-operator_]
  `a catch b`    | 16000 R    |                                | [_catch-operator_]
  `a :~+ T`      | 17000 L    | `__convert_widen__(a, T)`      | [_type-operator_]
  `a :~! T`      | 17000 L    | `__convert_truncate__(a, T)`   | [_type-operator_]
  `a :~? T`      | 17000 L    | `__convert_narrow__(a, T)`     | [_type-operator_]
  `a :+ T`       | 17000 L    |                                | [_type-operator_]
  `a :! T`       | 17000 L    |                                | [_type-operator_]
  `a :? T`       | 17000 L    |                                | [_type-operator_]
  `a : T`        | 17000 L    |                                | [_type-operator_]
  `a = b`        | 18000 R    | `__extend__(a, b)`             | [_variable-definition_]
  `a <- b`       | 18000 R    | `__assign__(a, b)`             | [_variable-definition_]
  `a += b`       | 18000 R    | `__inplace_add__(a, b)`        |
  `a -= b`       | 18000 R    | `__inplace_sub__(a, b)`        |
  `a *= b`       | 18000 R    | `__inplace_mul__(a, b)`        |
  `a /= b`       | 18000 R    | `__inplace_div__(a, b)`        |
  `a %= b`       | 18000 R    | `__inplace_mod__(a, b)`        |
  `a <<= b`      | 18000 R    | `__inplace_sll__(a, b)`        |
  `a >>= b`      | 18000 R    | `__inplace_sar__(a, b)`        |
  `a &>>= b`     | 18000 R    | `__inplace_slr__(a, b)`        |
  `a &= b`       | 18000 R    | `__inplace_and__(a, b)`        |
  `a ^= b`       | 18000 R    | `__inplace_xor__(a, b)`        |
  `a \|= b`      | 18000 R    | `__inplace_or__(a, b)`         |

> [!note]
>  * `a = b` and `a <- b`: are assignment operators or variable definitions
>    depending on the context.
>  * `@A b`: attributes are parsed as-if they are prefix operators, the
>    annotations are later moved to the proper sub-expression.
>  * `.<name>`: The namespace traversal operator searches the name in a
>    different namespace depending on the number of prefix dots.


## Semantics

An _expression_ is a sequence of symbols that can be evaluated to produce a
value. When the result of the expression is not used, the restriction on the
type of the result is relaxed.

For parsing expressions an algorithm like [Shunting
Yard](https://en.wikipedia.org/wiki/Shunting-yard_algorithm) is used.
The other expressions listed in this document are terminal expressions which
are parsed outside of the shunting yard.

