# continue-statement

## Syntax

_continue-statement_ := `continue` [_label_]__?__ `;`

[_label_]: label.md

## Semantics

`continue` ends the current loop iteration and resumes at the loop's next
iteration. An optional label continues the named enclosing control expression.
