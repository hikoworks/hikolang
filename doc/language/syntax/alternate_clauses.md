# alternate-clauses

[_attribute_]: attribute.md
[_catch-clauses_]: catch_clauses.md
[_code-block_]: code_block.md

## Syntax

_alternate-clauses_ := _alternate-clauses-1_ __|__ _alternate-clauses-2_

_alternate-clauses-1_ :=\
    [_catch-clauses_]\
    __(__ `elif` `(` [_condition-expression_] `)` [_attribute_]__*__ [_code-block_] [_catch-clauses_] __)*__\
    __(__ `else` [_attribute_]__*__ [_code-block_] __)?__\
    __(__ [_flow_name_] [_attribute_]__*__ [_code-block_] __)*__

_alternate-clauses-2_ :=\
    __(__ `else` [_attribute_]__*__ [_code-block_] __)?__\
    __(__ [_flow_name_] [_attribute_]__*__ [_code-block_] __)*__\
    [_catch-clauses_]

[_condition-expression_]: condition_expression.md
[_catch-expression_]: catch_expression.md
[_flow_name_]: identifier.md
[_statement-list]: statement_list.md


## Semantics

Bindings introduced by successful unpacking within a [_condition-expression_] of an
`if`, `while`, `for`, or `elif` clause are available to all clauses whose execution occurs
downstream of that successful evaluation.


### catch-clauses

[_catch-clauses_] handle errors and fatal errors produced while evaluating the
immediately preceding [_condition-expression_].

If `elif` clauses are present, [catch-clauses] must directly follow the [_condition-expression_]
of the preceding `if`, `for`, `while` or `elif` clause.

If no `elif` clauses are present, [_catch-clauses_] may appear after the `else`
and `empty` clauses.


### elif-clause

An `elif` clause is executed when the result of the `if`, `while`, or `for` condition,
or of the preceding `elif` condition, is false. If an `elif` clause is executed, its
condition is evaluated and its result determines which subsequent clause, if any, is executed.


### else-clause

The `else` clause is executed when the result of the `if`, `while`, or `for` condition,
or of every preceding `elif` condition, is false.


### flow-clause

The flow-clause, like `empty`, is executed when evaluation of the
[_condition-expression_] of an `if`, `while`, or `for` statement attempts to
propagate an flow-control in a context that does not permit non-values,
including when an non-value is:
 - used to initialize a variable or immutable that does not explicitly permit an
   non-value;
 - assigned to a variable that does not permit an empty value; or
 - used in a comparison that does not support empty values.

The flow-clause is implemented as a `catch (<flow-name>)`, but it is assigned to
the first condition-expression of a control-flow expression and may be placed
in different locations than catch-clauses.
