# underlying

[_fqname_]: fqname.md
[_type-list_]: type_list.md

## Syntax

_underlying_ := [_fqname_] __|__ `(` [_type-list_] `)`


## Semantics

An _underlying_ represents the underlying type of a type alias or a composite type.
If it is of the form [_fqname_], it refers to a named type. If it is of the form
`(` [_type-list_] `)`, it represents a tuple type composed of the types in the list.

