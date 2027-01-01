# syntax-metatype

[_id_]: id.md
[_fqname_]: fqname.md

## Syntax

_syntax-metatype_ := `syntax` `metatype` [_id_] [_fqname_] `;`

## Semantics

A syntax metatype declaration introduces a new metatype in the language,
associating it with an identifier is in a type-definition. The fqname
specifies the function to call which returns a type from the definition
passed to it.

