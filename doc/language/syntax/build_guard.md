# build-guard

[_expression_]: expression.md


## Syntax

_build-guard_ := `if` [_expression_]


## Semantics

A guard is used to conditionally compile:
 - The current file when used with a: `program`, `library`, `package` or
   `module` declaration.
 - Imports when it is used with `import` statements.

Since the [_expression_] must be evaluated before any file gets compiled,
this expression can only query information supplied by the compiler in the
`std.env` namespace; the `std.env` namespace is opened by default.
During prologue scanning, the supported operators are `not`, `and`, `or`,
`==`, and `!=`.

When the _guard_ is used on a `program`, `library`, `package`, or `module` declaration,
there may be multiple files with the same identifier. In this case only one
_guard_ may evaluate to `true`. You may also have one file with the same
identifier without a _guard_ which will be used as a fallback when all other
guards evaluate to `false`.

`import` statements do not need to be mutual exclusive, nor does it have
a fallback.
