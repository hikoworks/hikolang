# string-literal

## Syntax

_string-literal_ :=
  `"` *source-character*__*__ `"`
  __|__ `r"` *raw-source-character*__*__ `"`

## Semantics

A string literal produces a source string literal value. Source string literals
use escape sequences; raw string literals do not process escape sequences.

Ordinary string literals are enclosed in double quotes. A non-escaped double
quote ends the literal.

Raw string literals start with `r"` and end with `"`. They contain backslashes
and other characters without escape processing. A double quote is represented
inside a raw string by doubling it: `""`.

Examples:

```text
"hello\n"
r"he\lo"
r"""hello"`   // raw text: "hello"
r"hello"""     // raw text: hello"
```

String literals are described by the tokenizer in
[the tokenizer specification](../tokenizer.md).
