# import-zip

[_string-literal_]: string_literal.md
[_build-quard_]: build_guard.md

## Syntax

_import-zip_ := `import` `zip` _zip-url_ [_build-quard_]__?__ `;`

_zip-url_ := [_string-literal_]

## Semantics

Downloads and extracts a zip file into `.hkdeps/<name>-<hash>/` of the
host-repository. Modules located in the zip file can then be imported into any
module in the current repository.

The _string_literal_ is the URL of the zip file to download.

> [!NOTE]
> It is not an error if the zip-file fails to download or extract,
> unless none of the repositories satisfy module-import requirements.

### Build guard (optional)

The optional [_guard_expression_](guard_expression.md) is evaluated during the
prologue-scan phase of compilation, this checks if the `import` statment
should be processed or ignored.
