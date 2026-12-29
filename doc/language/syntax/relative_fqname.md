# relative-fqname

## Syntax

_relative-fqname_ := `.`__*__ [_id_] __(__ `.` [_id_] __)*__

[_id_]: id.md

## Semantics

A relative fully qualified name resolves from the current namespace or module
context. Leading dots control traversal toward parent namespaces.
