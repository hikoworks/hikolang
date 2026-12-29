# await-operator

## Syntax

_await-operator_ := `await` [_expression_]

[_expression_]: expression.md

## Semantics

`await` suspends the current execution and resumes it after the awaited
operation becomes available. The exact suspension and scheduling behavior is
defined by the awaited operation and the target execution context.

An `await` expression is valid only in a function whose return type or context
declares awaitability. Awaiting must not change the value, binding, or lifetime
semantics of the awaited expression.
