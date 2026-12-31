# signal-statement

[_id_]: id.md


## Syntax

_signal-statement_ := `signal` [_id_]__?__ `;`


## Semantics

The `signal` statement returns a flow signal from the function. The [_id_] is
introduced by the `syntax signal` directive.

The function will be internally marked as returning that signal, and the caller
must handle such flows.
