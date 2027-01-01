# Combined EBNF

This document combines the syntax sections from the individual language syntax
documents into a single grammar reference. Follow the links in the productions
to the source documents for further details, including semantics and examples.

## Syntax

_alternate-clauses_ := _alternate-clauses-1_ __|__ _alternate-clauses-2_

_alternate-clauses-1_ :=\
    [_catch-clauses_]\
    __(__ `elif` `(` [_condition-expression_] `)` [_attribute_]__*__ [_code-block_] [_catch-clauses_] __)*__\
    __(__ `else` [_attribute_]__*__ [_code-block_] __)?__\
    __(__ [_flow-name_] [_attribute_]__*__ [_code-block_] __)*__

_alternate-clauses-2_ :=\
    __(__ `else` [_attribute_]__*__ [_code-block_] __)?__\
    __(__ [_flow-name_] [_attribute_]__*__ [_code-block_] __)*__\
    [_catch-clauses_]

_argument-declaration_ :=\
      [_id_] [_type-specifier_]__?__ __(__ `=` [_expression_] __)?__\
    __|__ [_id_] `...` [_type-specifier_]__?__\
    __|__ `(` [_expression_] `)` [_type-specifier_]__?__

_argument-declaration-list_ := [_argument-declaration_] __(__ `,` [_argument-declaration_] __)*__ `,`__?__
`)`

_argument-list_ := _argument_ __(__ `,` _argument_ __)*__

_argument_ :=\
      [_expression_]\
    __|__ [_id_] `=` [_expression_]

_attribute_ := `@` [_fqname_] __(__ `(` [_argument-list_] `)` __)?__

_await-operator_ := `await` [_expression_]

_binding-expression_ :=\
      `&` [_expression_]\
    __|__ `&` `move` [_expression_]\
    __|__ `&` `const` [_expression_]\
    __|__ `&&` [_expression_]\
    __|__ `*` [_expression_]

_binding-type-selector-expression_ :=\
      `*` [_expression_]\
    __|__ `&` [_expression_]\
    __|__ `&` `const` [_expression_]\
    __|__ `&` `move` [_expression_]\
    __|__ `&&` [_expression_]

_break-statement_ :=\
      `break` [_label_]**?** `;`\
    __|__ `break` [_label_]**?**  `with` [_expression_]__?__ `;`\
    __|__ `break` [_label_]**?**  `throw` `fatal`__?__ [_id_] `;`

_build-guard_ := `if` [_expression_]

_call-operator_ :=\
      [_expression_] `(` [_argument-list_] `)` [_code-block_]__?__\
    __|__ [_expression_] `.` [_id_] `(` [_argument-list_] `)` [_code-block_]__?__

_catch-clauses_ :=\
    __(__ `catch` `(` [_error-list_] `)` [_attribute_]__*__ [_code-block_] __)*__\
    __(__ `catch` [_attribute_]__*__ [_code-block_] __)?__

_catch-operator_ :=\
      [_expression_] `catch` [_expression_]\
    __|__ [_expression_] `catch` `(` [_error-list_] `)` [_expression_]

_code-block_ := `{` [_statement-list_] `}`

_condition-expression_ := [_expression_]

_continue-statement_ := `continue` [_label_]__?__ `;`

_conversion-expression_ :=\
      [_expression_] [_type-operator_] __(__ `&` __|__ `&&` __|__ `*` __)__\
    __|__ [_expression_] [_type-operator_] [_expression_]\

_decimal-literal_ := [0-9]+

_do-clause_ := `do` [_attribute_]__*__ [_code-block_]

_documentation_ := `/**` text `*/`

_effect-list_ := _effect_ __(__ `,` _effect_ __)*__

_effect_ := __(__ `+` __|__ `-`  __|__ `!` __|__ `=` __)__ [_id_]

_empty-operator_ := [_expression_] `empty` [_expression_]

_error-list_ := [_fqname_] __(__ `,` [_fqname_] __)*__ `,`__?__

_expression_ :=\
      [_primary-expression_]\
    __|__ [_prefix-expression_]\
    __|__ [_suffix-expression_]\
    __|__ [_binary-expression_]

_primary-expression_ :=\
      `(` _expression_ `)`\
    __|__ [_code-block_]\
    __|__ [_integer-literal_]\
    __|__ [_float-literal_]\
    __|__ [_string-literal_]\
    __|__ [_tuple-literal_]\
    __|__ [_id_]\
    __|__ [_function-definition_]\
    __|__ [_try-control-expression_]\
    __|__ [_if-control-expression_]\
    __|__ [_iterator-for-control-expression_]\
    __|__ [_ranged-for-control-expression_]\
    __|__ [_while-control-expression_]\
    __|__ [_switch-control-expression_]

_prefix-expression_ :=\
      [_operator_] [_expression_]\
   __|__ [_binding-expression_]\
   __|__ [_binding-type-selector-expression_]\
   __|__ [_logical-operator_]\
   __|__ [_try-expression_]\
   __|__ [_await-operator_]\


_suffix-expression_ :=\
      [_expression_] [_operator_]\
    __|__ [_call-operator_]\
    __|__ [_index-operator_]\
    __|__ [_member-access_]\
    __|__ [_type-member-access_]\
    __|__ [_namespace-traversal-operator_]\
    

_binary-expression_ :=\
      [_expression_] [_operator_] [_expression_]\
    __|__ [_variable-definition_]\
    __|__ [_logical-operator_]\
    __|__ [_catch-operator_]\
    __|__ [_conversion-expression_]\

_file_ := [_prologue_] [_file-statement-list_]

_float-literal_ := decimal or hexadecimal floating-point literal

_flow-name_ := [_id_]

_fqname_ := `.`__*__ [_id_] __(__ `.` [_id_] __)*__

_function-definition_ :=\
    `fn` [_fqname_]__?__ __(__ `(` [_argument-declaration-list_]__?__ `)` __)?__
      [_function-return-type_]__?__\
    __(__ _constraint_ __)*__\
    _specifier_

_constraint_ :=\
      [_attribute_]\
    __|__ `require` `(` [_expression_] `)`\
    __|__ `expect` `(` [_expression_] `)`\
    __|__ `pre` `(` [_expression_] `)`\
    __|__ `post` `(` [_expression_] `)`

_specifier_ :=\
      [_attribute_]__*__ [_code-block_]\
    __|__ `=` `default` `;`\
    __|__ `=` `delete` `;`\
    __|__ `=` `extern` `;`\
    __|__ `=` `abstract` `;`\
    __|__ `=` `builtin` `;`

_function-return-type_ :=\
      `->` __(__ `yield` __|__ `await` __)*__ `(` [_expression_] `)`\
      `->` __(__ `yield` __|__ `await` __)*__ [_type-tuple-literal_]\
      `->` __(__ `yield` __|__ `await` __)*__ [_fqname_]

_goto-statement_ := `goto` [_label_] `;`

_id_ := _id-start_ __(__ _id-continue_ __)*__

_id-start_ := Unicode ID_Start characters plus `$`, `_`, `°`
_id-continue_ := Unicode ID_Continue characters plus `$`, `_`, `°`

_if-control-expression_ :=\
    [_do-clause_]__?__\
    `if` `(` [_init-expression_]__?__ [_condition-expression_] `)` [_attribute_]__*__ [_code-block_]\
    [_alternate-clauses_]

_import-git_ := `import` `git` _git-url_ __(__ _git-rev_ __)?__ [_build-guard_]__?__ `;`

_git-url_ := [_string-literal_]

_git-rev_ := [_string-literal_]

_import-lib_ := `import` `library` [_lib-name_] [_version-literal_]__?__ [_build-guard_]__?__ `;`

_lib-name_ := [_string-literal_]

_import-module_ := `import` [_relative-fqname_] [_build-guard_]__?__ `;`

_import-zip_ := `import` `zip` _zip-url_ [_build-guard_]__?__ `;`

_zip-url_ := [_string-literal_]

_index-operator_ :=
  [_expression_] `[` [_argument-list_] `]` [_code-block_]__?__
  __|__ [_expression_] `.` [_id_] `[` [_argument-list_] `]` [_code-block_]__?__

_init-expression_ := [_variable-definition_] `;`

_integer-literal_ :=\
      \[+-\]__?__ \[0-9\]__+__\
    __|__ \[+-\]__?__ `0` \[bB\] \[0-1\]__+__\
    __|__ \[+-\]__?__ `0` \[oO\] \[0-7\]__+__\
    __|__ \[+-\]__?__ `0` \[dD\] \[0-9\]__+__\
    __|__ \[+-\]__?__ `0` \[xX\] \[0-9a-fA-F\]__+__

_iterator-for-control-expression_ :=\
    [_do-clause_]__?__\
    `for` `(` [_variable-definition_]__?__ `;`  [_condition-expression_]__?__ `;` [_expression_]__?__ `)`\
        __(__ [_attribute_]__*__ [_code-block_] __)?__\
    [_alternate-clauses_]

_label_ := [_id_]

_left-expression_ := [_expression_]

_library-declaration_ := `library` [_string-literal_] [_version-literal_] [_build-guard_]__?__ `;`

`#` `line` [_decimal-literal_](syntax/decimal_literal.md) __(__ [_string-literal_](syntax/string_literal.md) __)__

_logical-operator_ :=\
      [_expression_] `and` [_expression_]
    __|__ [_expression_] `or` [_expression_]
    __|__ `not` [_expression_]

_member-access_ := [_expression_] `.` [_id_]

_module-declaration_ := `module` [_fqname_] [_version-literal_]__?__ [_build-guard_]__?__ `;`

_namespace-statement_ :=\
      `namespace` [_fqname_] `;`\
    __|__ `namespace` `;`

_namespace-traversal-operator_ := `::` [_id_] __|__ `::` [_fqname_]

_operator_ := _pattern-operator_ __|__ _keyword-operator_

_keyword-operator_ := [_id_]

_pattern-operator_ := Longest sequence of Pattern Syntax character sequence

_package-declaration_ := `package` [_fqname_] [_version-literal_] [_build-guard_]__?__ `;`

_positional-argument_ := `$` [_integer-literal_] 

_program-declaration_:= `program` [_string-literal_] [_version-literal_]__?__ [_build-guard_]__?__ `;`

_prologue_ := __(__ _prologue-directive_ __)*__ _prologue-final_

_prologue-directive_ :=\
      [_documentation_]\
    __|__ [_attribute_]\
    __|__ [_import-module_]\
    __|__ [_import-git_]\
    __|__ [_import-lib_]\
    __|__ [_import-zip_]

_prologue-final_ :=\
      [_module-declaration_]\
    __|__ [_package-declaration_]\
    __|__ [_program-declaration_]\
    __|__ [_library-declaration_]

_ranged-for-control-expression_ :=\
    [_do-clause_]__?__\
    `for` `(` [_left-expression_] `in` [_expression_] `)`\
        __(__ [_attribute_]__*__ [_code-block_] __)?__ \
    [_alternate-clauses_]

_relative-fqname_ := `.`__*__ [_id_] __(__ `.` [_id_] __)*__

_return-statement_ := `return` [_expression_]__?__ ';'

_shortcut-operator_ := [_expression_] (`and` __|__ `or`) [_expression_]

_signal-statement_ := `signal` [_id_]__?__ `;`

_statement_ :=\
      [_expression_](syntax/expression.md) `;`\
    __|__ [_return-statement_]\
    __|__ [_signal-statement_]\
    __|__ [_yield-statement_]\
    __|__ [_break-statement_] \
    __|__ [_continue-statement_]\
    __|__ [_goto-statement_]\
    __|__ [_namespace-statement_]\
    __|__ [_throw-statement_]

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

_string-literal_ :=
  `"` *source-character*__*__ `"`
  __|__ `r"` *raw-source-character*__*__ `"`

_superscript-integer-literal_ := \[⁺⁻\]__?__ \[⁰-⁹\]__+__

_switch-control-expression_ :=\
    [_do-clause_]__?__\
    `switch` `(` [_expression_]`)` `{`\
        __(__ `case` `(` [_expression_] `)` [_code-block_] __)*__\
        __(__ `default` [_code-block_] __)?__\
    `}`\
    __(__ `empty` `{` [_statement-list_] `}` __)?__\
    [_catch-clauses_]

_syntax-directive_ :=\
      [_syntax-effect_]\
    __|__ [_syntax-operator_]\
    __|__ [_syntax-signal_]\
    __|__ [_syntax-metatype_]\
    __|__ [_syntax-unit_]

_syntax-effect_ := `syntax` `effect` [_id_] __(__ `implies` `(` [_effect-list_] `)` __)?__ `;`

_syntax-metatype_ := `syntax` `metatype` [_id_] [_fqname_] `;`

_syntax-operator_ :=\
      `syntax` `operator` _associativity_ _precedence_ [_operator_] [_id_] `;`\
    __|__ `syntax` `operator` _associativity_ _precedence_ _keyword_ [_id_] `;`

_associativity_ := `left` __|__ `right` __|__ `prefix` __|__ `suffix`

_precedence_ := [_integer-literal_]

_keyword_ := [_id_]

_syntax-signal_ :=
      `syntax` `signal` [_id_] `;`\
    __|__ `syntax` `signal` [_id_] `error` `;`\
    __|__ `syntax` `signal` [_id_] `critical` `;`\

_syntax-unit_ :=
      `syntax` `unit` `space` _unit-domain_ `;`\
    __|__ `syntax` `unit` `base` [_prefix-name_]__?__ _unit-name_ _unit-domain_ `;`\
    __|__ `syntax` `unit` `derived` _unit-name_ [_unit-expression_] *unit-domain*__?__ `;`\
    __|__ `syntax` `unit` `prefix` _prefix-name_ _prefix-value_ _unit-domain_ `;`\
    __|__ `syntax` `unit` `tag` _unit-name_ `;`

_unit-domain_ := [_id_]

_unit-name_ := [_id_]

_prefix-name_ := [_id_]

_prefix-value_ := [_integer-literal_] [_superscript-integer-literal_]__?__

_throw-statement_ := `throw` [_id_]__?__ `;`

_try-control-expression_ :=
   `try` `{` [_statement-list_](syntax/statement_list.md) `}` [_catch-clauses_](syntax/catch_clauses.md)__?__

_try-expression_ := `try` [_expression_](syntax/expression.md)

_tuple-literal_ :=\
      `(` `,` `)`\
    __|__ `(` [_expression_] `,` `)`\
    __|__ `(` [_expression_] __(__ `,` [_expression_] __)+__ `,`__?__ `)`

_type-definition_ :=\
      [_meta-type_] [_fqname_]__?__ __(__ `:` [_underlying_] __)?__ [_code-block_]\
    __|__ [_meta-type_] `[` [_argument-declaration-list_](syntax/argument_declaration_list.md) `]` __(__ `:` [_underlying_] __)?__ [_code-block_]

_meta-type_ := [_fqname_](syntax/fqname.md)

_type-list_ := [_expression_] __(__ `,` [_expression_] __)*__ `,`__?__

_type-member-access_ := [_expression_] `::` [_id_]

_type-operator_ := `:~+` | `:~!` | `:~?` | `:+` | `:!` | `:?` | `:`

_type-specifier_ := [_type-operator_] [_expression_]

_type-tuple-literal_ :=\
      `(` `:` [_expression_] `,` `)`\
    __|__ `(` `:` [_expression_] __(__ `,` `:` [_expression_] __)+__ `,`__?__ `)`

_underlying_ := [_fqname_] __|__ `(` [_type-list_] `)`

_unit-expression_ :=\
      `(` _complex-unit-expression_ `)`\
    __|__ [_id_]\
    __|__ [_id_] [_superscript-integer-literal_]

_complex-unit-expression_ :=\
      `(` _complex-unit-expression_ `)`\
    __|__ [_id_]\
    __|__ _complex-unit-expression_ [_superscript-integer-literal_]\
    __|__ _complex-unit-expression_ `**` [_integer-literal_]\
    __|__ _complex-unit-expression_ `/` _complex-unit-expression_\
    __|__ _complex-unit-expression_ `*`__?__ _complex-unit-expression_\
    __|__ [_float-literal_] [_superscript-integer-literal_]__?__ `*`__?__ _complex-unit-expression_

_variable-definition_ :=\
      [_fqname_] [_type-specifier_]__?__ `=` _initializer_\
    __|__ [_fqname_] [_type-specifier_]__?__ `<-` _initializer_\
    __|__ [_fqname_] [_type-specifier_]__?__ `=` `global` `(` [_argument-declaration-list_](syntax/argument_declaration_list.md) `)` _initializer_\
    __|__ [_fqname_] [_type-specifier_]__?__ `<-` `global` `(` [_argument-declaration-list_](syntax/argument_declaration_list.md) `)` _initializer_\
    __|__ [_fqname_] [_type-specifier_]__?__ `=` [_expression_] __(__ `,` _index-expression_ __)?__\
    __|__ [_fqname_] [_type-specifier_]__?__ `<-` [_expression_] __(__ `,` _index-expression_ __)?__


_initializer_ :=\
      [_expression_]\
    __|__ `uninitialized`\
    __|__ `extern`\
    __|__ `default`

_index-expression_ := [_expression_]

_version-literal_ :=
    \[0-9\]__+__
    `.` __(__ \[0-9\]__+__ __|__ `*` __)__
    `.` __(__ \[0-9\]__+__ __|__ `*` __)__

_while-control-expression_ :=\
    [_do-clause_]__?__\
    `while` `(` [_init-expression_]__?__ [_condition-expression_] `)`\
        __(__ [_attribute_]__*__ [_code-block_] __)?__\
    [_alternate-clauses_]

_yield-statement_ := `yield` [_expression_]__?__ `;`

[_alternate-clauses_]: syntax/alternate_clauses.md
[_argument-declaration-list_]: syntax/argument_declaration_list.md
[_argument-declaration_]: syntax/argument_declaration.md
[_argument-list_]: syntax/argument_list.md
[_attribute_]: syntax/attribute.md
[_await-operator_]: syntax/await_operator.md
[_binding-expression_]: syntax/binding_expression.md
[_binding-type-selector-expression_]: syntax/binding_type_selector_expression.md
[_break-statement_]: syntax/break_statement.md
[_build-guard_]: syntax/build_guard.md
[_call-operator_]: syntax/call_operator.md
[_catch-clauses_]: syntax/catch_clauses.md
[_catch-operator_]: syntax/catch_operator.md
[_code-block_]: syntax/code_block.md
[_condition-expression_]: syntax/condition_expression.md
[_continue-statement_]: syntax/continue_statement.md
[_conversion-expression_]: syntax/conversion_expression.md
[_do-clause_]: syntax/do_clause.md
[_documentation_]: syntax/documentation.md
[_effect-list_]: syntax/effect_list.md
[_empty-operator_]: syntax/empty_operator.md
[_error-list_]: syntax/error_list.md
[_expression_]: syntax/expression.md
[_file-statement-list_]: syntax/statement_list.md
[_file_]: syntax/file.md
[_float-literal_]: syntax/float_literal.md
[_flow-name_]: syntax/flow_name.md
[_fqname_]: syntax/fqname.md
[_function-definition_]: syntax/function_definition.md
[_function-return-type_]: syntax/function_return_type.md
[_goto-statement_]: syntax/goto_statement.md
[_id_]: syntax/id.md
[_if-control-expression_]: syntax/if_control_expression.md
[_import-git_]: syntax/import_git.md
[_import-lib_]: syntax/import_library.md
[_import-module_]: syntax/import_module.md
[_import-zip_]: syntax/import_zip.md
[_index-operator_]: syntax/index_operator.md
[_init-expression_]: syntax/init_expression.md
[_integer-literal_]: syntax/integer_literal.md
[_iterator-for-control-expression_]: syntax/iterator_for_control_expression.md
[_label_]: syntax/label.md
[_left-expression_]: syntax/left_expression.md
[_library-declaration_]: syntax/library_declaration.md
[_logical-operator_]: syntax/logical_operator.md
[_member-access_]: syntax/member_access.md
[_module-declaration_]: syntax/module_declaration.md
[_namespace-statement_]: syntax/namespace_statement.md
[_namespace-traversal-operator_]: syntax/namespace_traversal_operator.md
[_operator_]: syntax/operator.md
[_package-declaration_]: syntax/package_declaration.md
[_positional-argument_]: syntax/positional_argument.md
[_program-declaration_]: syntax/program_declaration.md
[_prologue_]: syntax/prologue.md
[_ranged-for-control-expression_]: syntax/ranged_for_control_expression.md
[_relative-fqname_]: syntax/relative_fqname.md
[_return-statement_]: syntax/return_statement.md
[_shortcut-operator_]: syntax/shortcut_operator.md
[_signal-statement_]: syntax/signal_statement.md
[_statement-list_]: syntax/statement_list.md
[_statement_]: syntax/statement.md
[_string-literal_]: syntax/string_literal.md
[_superscript-integer-literal_]: syntax/superscript_integer_literal.md
[_switch-control-expression_]: syntax/switch_control_expression.md
[_syntax-directive_]: syntax/syntax_directive.md
[_syntax-effect_]: syntax/syntax_effect.md
[_syntax-metatype_]: syntax/syntax_metatype.md
[_syntax-operator_]: syntax/syntax_operator.md
[_syntax-signal_]: syntax/syntax_signal.md
[_syntax-unit_]: syntax/syntax_unit.md
[_throw-statement_]: syntax/throw_statement.md
[_try-control-expression_]: syntax/try_control_expression.md
[_try-expression_]: syntax/try_expression.md
[_tuple-literal_]: syntax/tuple_literal.md
[_type-definition_]: syntax/type_definition.md
[_type-list_]: syntax/type_list.md
[_type-member-access_]: syntax/type_member_access.md
[_type-operator_]: syntax/type_operator.md
[_type-specifier_]: syntax/type_specifier.md
[_type-tuple-literal_]: syntax/type_tuple_literal.md
[_underlying_]: syntax/underlying.md
[_unit-expression_]: syntax/unit_expression.md
[_variable-definition_]: syntax/variable_definition.md
[_version-literal_]: syntax/version_literal.md
[_while-control-expression_]: syntax/while_control_expression.md
[_yield-statement_]: syntax/yield_statement.md
[Units and Tags]: units_and_tags.md
