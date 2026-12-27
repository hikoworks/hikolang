# statement-list

[_attribute_]: attribute.md
[_break_]: break.md
[_code-block_]: code_block.md
[_continue_]: continue.md
[_documentation_]: documentation.md
[_directive_]: directive.md
[_goto_]: goto.md
[_label_]: label.md
[_statement_]: statement.md
[_syntax-directive_]: syntax_directive.md

## Syntax

_statement-list_ := __(__\
      [_documentation_]\
    __|__ [_attribute_]\
    __|__ [_label_] `:`\
    __|__ [_statement_]\
__)*__

_file-statement-list_ := __(__\
      [_documentation_]\
    __|__ [_attribute_]\
    __|__ [_label_] `:`\
    __|__ [_statement_]\
    __|__ [_syntax-directive_]
__)*__


> [!NOTE]
> For a discussion on the use of semicolons in statement lists see
> [tokenizer; Semicolon and comma handling](../tokenizer.md#semicolon-and-comma-handling). 


## Semantics

[_label_] are targets for control flow statements such as [_goto_],
[_break_], and [_continue_]. For example, a label placed
on a loop statement can be used as a target for a [_break_] or
[_continue_] statement.

[_documentation_] can appear once in front of a compatible statement to
document, it is
a reportable error if the documentation does not document a statement.

[_attribute_]s modify a statement, they are gathered together and attached to
the statement following them.

A _file-statement-list_ represents the top-level sequence of statements in a
file; it may include [_syntax-directive_]s to modify the syntax of the language.

[_syntax-directive_] are used to modify the syntax of the language. They take
effect immediately and influence the parsing and evaluation of the code that
follows them.
