# Combined EBNF

_alternate-clauses_ := _alternate-clauses-1_ __|__ _alternate-clauses-2_

_alternate-clauses-1_ :=\
    [_catch-clauses_]\
    __(__ `elif` `(` [_condition-expression_] `)` [_attribute_]__*__ [_code-block_] [_catch-clauses_] __)*__\
    __(__ `else` [_attribute_]__*__ [_code-block_] __)?__\
    __(__ [_flow_name_] [_attribute_]__*__ [_code-block_] __)*__

_alternate-clauses-2_ :=\
    __(__ `else` [_attribute_]__*__ [_code-block_] __)?__\
    __(__ [_flow_name_] [_attribute_]__*__ [_code-block_] __)*__\
    [_catch-clauses_]

_argument-declaration_ :=\
      [_id_] [_type-specifier_]__?__ __(__ `=` [_expression_] __)?__\
    __|__ [_id_] `...` [_type-specifier_]__?__\
    __|__ `(` [_expression_] `)` [_type-specifier_]__?__

_argument_declaration_list := [_argument-declaration_] __(__ `,` [_argument-declaration_] __)*__ `,`__?__
`)`

_argument-list := _argument_ __(__ `,` _argument_ __)*__

_argument_ :=\
      [_expression_]\
    __|__ [_id_] `=` [_expression_]

_attribute_ := `@` [_fqname_] __(__ `(` [_argument-list_] `)` __)?__

_binding-operator_ :=\
      `&` __(__ `move` __|__ `const` __)?__ [_expression_]\
    __|__ `&&` [_expression_]\
    __|__ `*` [_expression_]

Bracketed text is a sequence of characters with proper nesting of brackets.

The parser will keep track of the following:
 - Nesting level of the following brackets:
   - Parentheses `(` `)`
   - Square brackets `[` `]`
   - Curly braces `{` `}`
 - It ignores brackets that are inside string literals, using the quotation
   marks `"`, `'` or `\``.
 - Quotation marks inside string literals can be escaped with a backslash `\`.
 - Brackets and quotes inside comments are ignored. Comments start with `//`,
   `;` or `#` and end at the end of the line.
 - Any valid Unicode character can be used inside the bracketed text.

_break_statement_ :=\
      `break` [_label_]**?** `;`\
    __|__ `break` [_label_]**?**  `with` [_expression_]__?__ `;`\
    __|__ `break` [_label_]**?**  `throw` `fatal`__?__ [_id_] `;`

_build-guard_ := `if` [_expression_]

_build-guard-expression_ :=\
      `(` _build-guard-expression_ `)`\
    __|__ `not` _build-guard-expression_\
    __|__ _build-guard-expression_ `and` _build-guard-expression_\
    __|__ _build-guard-expression_ `or` _build-guard-expression_\
    __|__ _build-guard-expression_ `in` _build-guard-expression_\
    __|__ _build-guard-expression_ `not` `in` _build-guard-expression_\
    __|__ _build-guard-expression_ `==` _build-guard-expression_\
    __|__ _build-guard-expression_ `!=` _build-guard-expression_\
    __|__ _build-guard-expression_ `<` _build-guard-expression_\
    __|__ _build-guard-expression_ `>` _build-guard-expression_\
    __|__ _build-guard-expression_ `<=` _build-guard-expression_\
    __|__ _build-guard-expression_ `>=` _build-guard-expression_\
    __|__ [_fqname_]\
    __|__ [_string-literal_]\
    __|__ [_version-literal_]\
    __|__ [_integer-literal_]\
    __|__ [_boolean-literal_]


### Operators

The following operators are available in the build guard expression:

 - `and`: Short-cutting logical AND
 - `or`: Short-cutting logical OR
 - `not`: Logical not
 - `in`: Check if a value is in the array
 - `not in`: Check if a value is not in the array
 - `==`: Compare equal
 - `!=`: Compare not equal
 - `<`: Compare less
 - `>`: Compare greater
 - `<=`: Compare less-or-equal
 - `>=`: Compare greater-or-equal
 - `(` `)`: brackets


### Types

  | type          | false  |
  |:------------- |:------ |
  | bool          | false  |
  | integer       | 0      |
  | string        | ""     |
  | array[string] | []     |


### Constants

For many of the constants its string type is a pseudo-enum or pseudo-flag. If a
constant is compared with a string that does not match any of the possible
values a warning is given. It is only a warning because future compilers
may have the value defined.

Beyond the constants listed below, you may add custom constants to the compiler
with the `--define` command line option, or the `HKDEFINE` environment variable.


#### lang.version : version

The version of the language


#### lang.features : array[string]

Checks for the availability of language features.


#### compiler.name : string

The name of the compiler


#### compiler.version : version

The version of the compiler


#### compiler.features : array[string]

Checks for the availability of compiler features.


#### build.type : string

  | value         | description                                 |
  |:------------- |:------------------------------------------- |
  | "debug"       | Compiling for debugging with extra checks.  |
  | "release"     | Compiling for performance.                  |


#### os.name : string

  | value             | description                                            |
  |:----------------- |:------------------------------------------------------ |
  | "Windows"         | The Microsoft Windows desktop Operating System         |
  | "Linux"           | The Linux desktop Operating System                     |
  | "Android"         | Operating System for Android mobile phones             |
  | "Android TV"      | Operating System for Android TVs and settop-boxes      |
  | "Wear OS"         | Operating System for Android watches                   |
  | "Meta Horizon OS" | Operating System for Android VR/AR headset             |
  | "macOS"           | The Mac OS X, OS X & macOS desktop operating system.   |
  | "iOS"             | Operating System for iPhone.                           |
  | "iPadOS"          | Operating System for iPad.                             |
  | "watchOS"         | Operating System for iWatch.                           |
  | "tvOS"            | Operating System for Apple TV.                         |
  | "audioOS"         | Operating System for HomePod.                          |
  | "visionOS"        | Operating System for Vision Pro.                       |
  | "bridgeOS"        | Apple's embedded Operating System.                     |


#### os.version : version

The version of the operating system, the version number used is depended on
the operating system itself:

 - "linux": The Linux kernel semantic version
 - "macos": The operating system's full semantic version
 - "windows":
   + Windows NT 4.0: 4.0.0
   + Windows 2000: 5.0.0
   + Windows XP: 5.1.0, 5.2.0
   + Windows Vista: 6.0.0
   + Windows 7: 7.0.0
   + Windows 8: 8.0.0, 8.1.0
   + Windows 10:
     * 1507 -> 10.15.7
     * 1511 -> 10.15.11
     * 20H2 -> 10.20.2
     * 21H1 -> 10.21.1
     * 22H2 -> 10.22.2
   + Windows 11:
     * 21H1 -> 11.21.1 (note: Windows 10 went up to 22H2)
     * 25H2 -> 11.25.2

#### os.kernel : string

  | value         | description                                            |
  |:------------- |:------------------------------------------------------ |
  | "Windows"     | Compiling for the Microsoft Windows operating system.  |
  | "Linux"       | Compiling for the Linux operating system.              |
  | "Darwin"      | Compiling for the Darwin operating system.             |

#### os.kernel.version : version

The version number of the kernel

#### os.full_name : string

The full name and version of the operating system.


#### os.platform : array[string]

In certain cases it is possible to compile for multiple platforms at the same
time for example for "phone" and "pad".

  | value         | description                                            |
  |:------------- |:------------------------------------------------------ |
  | "terminal"    | Compile as a terminal application.                     |
  | "service"     | Compile as a background service.                       |
  | "kernel"      | Compile as a kernel space driver.                     |
  | "desktop"     | Compile as a desktop application.                      |
  | "phone"       | Compile for a phone.                                   |
  | "pad"         | Compile for a pad.                                     |
  | "tv"          | Compile for a tv.                                      |
  | "watch"       | Compile for a watch.                                   |
  | "vision"      | Compile for a VR/AR headset.                           |
  | "audio"       | Compile for a speaker/pod device.                      |
  | "car"         | Compile for a car.                                     |

#### os.features : array[string]

Features that are available in the OS. Operating systems lately have been
diverging while sharing a large feature set between them.


#### cpu.arch : string

  | value         | description                                            |
  |:------------- |:------------------------------------------------------ |
  | "x86"         | Compile for Intel / AMD x86 or x86_64 processors.      |
  | "arm"         | Compile for ARM processors.                            |


#### cpu.arch.version : version

 - For "x86" CPUs the following versions are defined:
   + 0.0.0: x86
   + 0.1.0: x86 nocona: 32-bit mode, 64-bit general purpose registers
   + 1.0.0: x86-64-v1
   + 2.0.0: x86-64-v2
   + 3.0.0: x86-64-v3
   + 4.0.0: x86-64-v4


#### cpu.endian : string

  | value         | description                                            |
  |:------------- |:------------------------------------------------------ |
  | "big"         | Compile for big-endian memory layout                   |
  | "little"      | Compile for little-endian memory layout.               |


#### cpu.width : integer

Number of bits of the CPU addressing mode: 32 or 64 bits.


#### cpu.limb.width : integer

Number of bits of a register that is used for limbs of arbitrary sized integers.
In most cases this means the register which has carry-in/out for adds, and hi/lo
register output for multiplication.


#### cpu.features : array[string]

The CPU features that will guaranteed be available on the CPU.

 - x86:
   + "CMOV", "CX8", "FPU", "FXSR", "MMX", "OSFXSR", "SCE", "SSE", "SSE2"
   + "CMPXCHG16B", etc


#### cpu.optionals : array[string]

Optional features that may be available on the CPU. These features must be
checked for at runtime.

See `cpu.features` for the possible values.


#### target.\*, this.\*

Using the `target.*` and `this.*` constants you can specifically check the
`build`, `os`, `cpu` constants for the target machine and this machine
seperately.

This is needed when cross compiling applications, combined with the fact that
during compilation part of the code is executed on the current (this) machine.

_call-operator_ :=\
      [_expression_] `(` [_argument-list_][_argument-list_--2] `)` [_code-block_]__?__\
    __|__ [_expression_] `.` [_id_] `(` [_argument-list_][_argument-list_--2] `)` [_code-block_]__?__

_index-operator_ :=\
      [_expression_] `[` [_argument-list_][_argument-list_--2] `]` [_code-block_]__?__\
    __|__ [_expression_] `.` [_id_] `[` [_argument-list_][_argument-list_--2] `]` [_code-block_]__?__

_catch-clauses_ :=\
    __(__ `catch` `(` [_error-list_] `)` [_attribute_]__*__ [_code-block_][_code-block_--2] __)*__\
    __(__ `catch` [_attribute_]__*__ [_code-block_][_code-block_--2] __)?__

_catch-operator_ :=\
      [_expression_] `catch` [_expression_]\
    __|__ [_expression_] `catch` `(` [_error-list_] `)` [_expression_]

_code-block_ := `{` [_statement-list_] `}`

_condition-expression_ := [_expression_]


### condition-expression

A _condition-expression_ is an [_expression_] which
results in a value that is convertible to a boolean value.

The [_expression_] is not allowed to be an assignment expression.
This is to prevent a common bug; confusing `=` with `==`.

> [!TIP]
> The compiler will report an error if the expression is an
> assignment. To bypass this restriction, use a
> subexpression: `(` [_expression_] `)`

_conversion-expression_ :=\
      [_expression_] [_type-operator_] __(__ `&` __|__ `&&` __|__ `*` __)__\
    __|__ [_expression_] [_type-operator_] [_type-expression_]\

_decimal-literal_ := [0-9]+

_do-clause_ := `do` [_attribute_]__*__ [_code-block_]

_documentation_ := `/**` see below `*/`

_effect-list_ := _effect_ __(__ `,` _effect_ __)*__

_effect := __(__ `+` __|__ `-`  __|__ `!` __|__ `=` __)__ [_id_]

_empty-operator_ := [_expression_] `empty` [_expression_]

_file_ := [_prologue_] [_file-statement-list_]

_fqname_ := `.`__*__ [_id_] __(__ `.` [_id_] __)*__

_function-definition_ :=\
    `fn` [_fqname_]__?__ __(__ `(` [_argument-declaration-list_]__?__ `)` __)?__
      [_function-return-type_]__?__\
    *constraint*__*__\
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
      `->` __(__ `yield` __|__ `await` __)*__ `(` [_type-expression_] `)`\
      `->` __(__ `yield` __|__ `await` __)*__ [_type-tuple-literal_]\
      `->` __(__ `yield` __|__ `await` __)*__ [_fqname_]

Identifiers follow the Unicode UAX #31 (Unicode Identifier and Syntax) rules for
identifiers. Identifiers are case-sensitive. The following characters are added
as part of ID_Start and ID_Continue character classes:
 - `$` (DOLLAR SIGN)
 - `_` (UNDERSCORE)
 - `°` (DEGREE SIGN) This is used for units.

_if-control-expression_ :=\
    [_do-clause_]__?__\
    `if` `(` [_init_expression_]__?__ [_condition-expression_] `)` [_attribute_][_attribute_--2]__*__ [_code-block_][_code-block_--3]\
    [_alternate-clauses_]

_import-git_ := `import` `git` _git-url_ *git-rev*__?__
    [_build-quard_](syntax/build_guard.md)__?__ `;`

git-url := [_string-literal_](syntax/string_literal.md)

git-rev := [_string-literal_](syntax/string_literal.md)

_import-lib_ := `import` `library` _lib-name_
    [_version-literal_](syntax/version_literal.md)__?__
    [_build-quard_](syntax/build_guard.md)__?__ `;`

lib-name := [_string-literal_](syntax/string_literal.md)

_import-module_ := `import` [_relative-fqname_] [_build-quard_]__?__ `;`

_import-zip_ := `import` `zip` _zip-url_
    [_build-quard_](syntax/build_guard.md)__?__ `;`

zip-url := [_string-literal_](syntax/string_literal.md)

_init_expression_ := [_variable_definition_] `;`

_integer-literal_ :=\
      \[+-\]__?__ \[0-9\]__+__\
    __|__ \[+-\]__?__ `0` \[bB\] \[0-1\]__+__\
    __|__ \[+-\]__?__ `0` \[oO\] \[0-7\]__+__\
    __|__ \[+-\]__?__ `0` \[dD\] \[0-9\]__+__\
    __|__ \[+-\]__?__ `0` \[xX\] \[0-9a-fA-F\]__+__

_iterator-for-loop-control-expression_ :=\
    [_do-clause_]__?__\
    `for` `(` [_variable_definition_]__?__ `;`  [_condition_expression_]__?__ `;` [_expression_]__?__ `)`\
        __(__ [_attribute_]__*__ [_code-block_] __)?__\
    [_alternate-clauses_]

_label_ := [_id_]

_library-declaration_ := `library` [_string-literal_] [_version-literal_]
    [_build-guard_]__?__ `;`

`#line` [_decimal-literal_](syntax/decimal_literal.md) __(__ [_string-literal_](syntax/string_literal.md) __)__

logical-operators :=\
  [_expression_](syntax/expression.md) `and` [_expression_](syntax/expression.md) __|__
  [_expression_](syntax/expression.md) `or` [_expression_](syntax/expression.md) __|__
  `not` [_expression_](syntax/expression.md)

_make-optional-operator_ := `?` [_expression_]

_module-declaration_ := `module` [_fqname_]
    [_version-literal_]__?__ [_build-guard_]__?__ `;`

_name-member_ := [_id_] _index_**?** _associated-type_**?**

_index_ := `@` [_integer-literal_]

_associated-type_ := `=` [_type-expression_]

namespace-statement :=\
      `namespace` [_fqname_] `;`\
    __|__ `namespace` `;`

Operators are the longest sequence of Pattern Syntax characters defined by
Unicode UAX #31 (Unicode Identifier and Syntax). Excluding any characters
that are part of:
 * Brackets: `(`, `)`, `{`, `}`, `[`, `]`
 * Punctuation: `;`, `,`

_package-declaration_ := `package` [_fqname_]
   [_version-literal_] [_build-guard_]__?__ `;`

_program-declaration_:= `program` [_string-literal_]
    [_version-literal_]__?__ [_build-guard_]__?__ `;`

_prologue_ := *prologue-directive*__*__ _prologue-final_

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

_ranged-for-loop-control-expression_ :=\
    [_do-clause_]__?__\
    `for` `(` [_left-expression_] `in` [_expression_] `)`\
        __(__ [_attribute_]__*__ [_code-block_][_code-block_--2] __)?__ \
    [_alternate-clauses_]


_range-expression_, _start-expression_, _condition-expression_, and
_increment-expression_ are all [_expression_]s.

_return-statement_ := `return` [_expression_]__?__ ';'

signal-statement_ := `signal` [_id_]__?__ `;`

_statement_ :=\
      [_expression_](syntax/expression.md) `;`\
    __|__ [_return-statement_]\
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


> [!NOTE]
> For a discussion on the use of semicolons in statement lists see
> [tokenizer; Semicolon and comma handling](tokenizer.md#semicolon-and-comma-handling). 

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
    __|__ [_syntax-unit_]

syntax-effect := `syntax` `effect` [_id_] __(__ `implies` `(` [_effect-list_] `)` __)?__ `;`

_syntax-operator_ :=\
      `syntax` `operator` _associativity_ _precedence_ [_operator_] [_id_] `;`\
    __|__ `syntax` `operator` _associativity_ _precedence_ _keyword_ [_id_] `;`

_associativity_ := `left` __|__ `right` __|__ `prefix` __|__ `suffix`

precedence := [_integer_literal_]

_keyword_ := [_id_]

syntax-signal :=
      `syntax` `signal` [_id_] `;`\
    __|__ `syntax` `signal` [_id_] `error` `;`\
    __|__ `syntax` `signal` [_id_] `critical` `;`\

syntax-base :=
      `syntax` `unit` `space` _unit-domain_ `;`\
    __|__ `syntax` `unit` `base` [_prefix-name_]__?__ _unit-name_ _unit-domain_ `;`\
    __|__ `syntax` `unit` `derived` _unit-name_ [_unit-expression_] *unit-domain*__?__ `;`\
    __|__ `syntax` `unit` `prefix` _prefix-name_ _prefix-value_ _unit-domain_ `;`\
    __|__ `syntax` `unit` `tag` _unit-name_ `;`

_unit-domain_ := [_id_]

_unit-name_ := [_id_]

_prefix-name_ := [_id_]

_prefix-value_ := [_integer-literal_] [_superscript-literal_]__?__

_throw-statement_ := `throw` [_id_]__?__ `;`

_try-controld_expression :=
   `try` `{` [_statement-list_](syntax/statement_list.md) `}` [_catch_clauses_](syntax/catch_clauses.md)__?__

`try` [_expression_](syntax/expression.md)

_tuple-literal_ :=\
      `(` `,` `)`\
    __|__ `(` [_expression_] `,` `)`\
    __|__ `(` [_expression_] __(__ `,` [_expression_] __)+__ `,`__?__ `)`

_type_definition_ :=\
      _meta_type_ [_fqname_]__?__ __(__ `:` [_underlying_] __)?__ [_code-block_]\
    __|__ _meta_type_ `[` [_argument_declaration_list_](syntax/argument_declaration_list.md) `]` __(__ `:` [_underlying_] __)?__ [_code-block_]

_meta_type_ := [_fqname_](syntax/fqname.md)

_underlying_ := [_fqname_] __|__ `(` [_type-list_] `)`

_type-expression_ := _expression_**?**

[_type-expression_](syntax/type_expression.md) __(__ `,` [_type_expression_](syntax/type_expression.md) __)*__ `,`__?__

_type-specifier_ := [_type-operator_] [_type-expression_]

_type-tuple_literal_ :=\
      `(` `,` `)`\
    __|__ `(` [_type-expression_] `,` `)`\
    __|__ `(` [_type-expression_] __(__ `,` [_type-expression_] __)+__ `,`__?__ `)`

_underlying_ := [_fqname_] __|__ `(` [_type-list_] `)`

_unit-expression_ :=\
      `(` _complex-unit-expression_ `)`\
    __|__ [_id_]\
    __|__ [_id_] [_superscript_integer_literal_]

_complex-unit-expression_ :=\
      `(` _complex-unit-expression_ `)`\
    __|__ [_id_]\
    __|__ _complex-unit-expression_ [_superscript_integer_literal_]\
    __|__ _complex-unit-expression_ `**` [_integer_literal_]\
    __|__ _complex-unit-expression_ `/` _complex-unit-expression_\
    __|__ _complex-unit-expression_ `*`__?__ _complex-unit-expression_\
    __|__ [_float_literal_] [_superscript_integer_literal_]__?__ `*`__?__ _complex-unit-expression_

_variable-definition_ :=\
      [_fqname_] [_type-specifier_]__?__ `=` _initializer_\
    __|__ [_fqname_] [_type-specifier_]__?__ `<-` _initializer_\
    __|__ [_fqname_] [_type-specifier_]__?__ `=` `global` `(` [_argument_declaration_list_](syntax/argument_declaration_list.md) `)` _initializer_\
    __|__ [_fqname_] [_type-specifier_]__?__ `<-` `global` `(` [_argument_declaration_list_](syntax/argument_declaration_list.md) `)` _initializer_\
    __|__ [_fqname_] [_type-specifier_]__?__ `=` [_type-expression_] __(__ `,` _index-expression_ __)?__\
    __|__ [_fqname_] [_type-specifier_]__?__ `<-` [_type-expression_] __(__ `,` _index-expression_ __)?__


_initializer_ :=\
      [_expression_]\
    __|__ `unintialized`\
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

[_alternate-clauses_]: syntax/alternate_clauses.md
[_argument-declaration-list_]: syntax/argument_declaration_list.md
[_argument-declaration_]: syntax/argument_declaration.md
[_argument-list_]: syntax/argument_chain.md
[_argument-list_--2]: syntax/argument_list.md
[_attribute_]: syntax/attribute.md
[_attribute_--2]: syntax/annotation.md
[_attributes_]: syntax/attributes.md
[_await-operator_]: syntax/await_operator.md
[_binding-operator_]: syntax/binding_operator.md
[_binding-selector_]: syntax/binding_selector.md
[_body_]: syntax/body.md
[_boolean-literal_]: syntax/boolean_lite
[_break-statement_]: syntax/break_statement.md
[_break_]: syntax/break.md
[_build-guard-expression_]: syntax/build_guard_expression.md
[_build-guard_]: syntax/build_guard.md
[_build-quard_]: syntax/build_guard.md
[_call-operator_]: syntax/call_operator.md
[_catch-clauses_]: syntax/catch_clauses.md
[_catch-expression_]: syntax/catch_expression.md
[_catch-operator_]: syntax/catch_operator.md
[_clause_]: syntax/clause.md
[_code-block_]: syntax/code_block.md
[_code-block_--2]: syntax/code-block.md
[_code-block_--3]: syntax/code_black.md
[_condition-expression_]: syntax/condition_expression.md
[_condition_expression_]: syntax/condition_expression.md
[_context-argument_]: syntax/context_argument.md
[_continue-statement_]: syntax/continue_statement.md
[_continue_]: syntax/continue.md
[_directive_]: syntax/directive.md
[_do-clause_]: syntax/do_clause.md
[_documentation_]: syntax/documentation.md
[_effect-list_]: syntax/effect_list.md
[_empty-operator_]: syntax/empty_operator.md
[_enum_]: syntax/enum.md
[_error-list_]: syntax/error_list.md
[_expression_]: syntax/expression.md
[_file-statement-list_]: syntax/statement_list.md
[_file_]: syntax/file.md
[_float-literal_]: syntax/float_literal.md
[_flow_name_]: syntax/identifier.md
[_for-control-expression_]: syntax/for_control_expression.md
[_fqname_]: syntax/fqname.md
[_function-definition_]: syntax/function_definition.md
[_function-return-type_]: syntax/function_return_type.md
[_function_definition_]: syntax/function_definition.md
[_goto-statement_]: syntax/goto_statement.md
[_goto_]: syntax/goto.md
[_id_]: syntax/id.md
[_if-control-expression_]: syntax/if_control_expression.md
[_import-git_]: syntax/import_git.md
[_import-lib_]: syntax/import_lib.md
[_import-module_]: syntax/import_module.md
[_import-zip_]: syntax/import_zip.md
[_index-operator_]: syntax/index_operator.md
[_init-expression_]: syntax/init_expression.md
[_init_expression_]: syntax/init_expression.md
[_integer-literal_]: syntax/integer_literal.md
[_integer_literal_]: syntax/integer_literal.md
[_iterative-for-control-expression_]: syntax/iterative_for_control_expression.md
[_label_]: syntax/label.md
[_left-expression_]: syntax/left_expression.md
[_library-declaration_]: syntax/library_declaration.md
[_member-access_]: syntax/member_access.md
[_module-declaration_]: syntax/module_declaration.md
[_namespace-statement_]: syntax/namespace_statement.md
[_namespace-traversal-operator_]: syntax/namespace_traversal_operator.md
[_operator_]: syntax/operator.md
[_package-declaration_]: syntax/package_declaration.md
[_positional-argument_]: syntax/positional_argument.md
[_program-declaration_]: syntax/program_declaration.md
[_prologue_]: syntax/prologue.md
[_qualifier_]: syntax/qualifier.md
[_ranged-for-control-expression_]: syntax/ranged_for_control_expression.md
[_relative-fqname_]: syntax/relative_fqname.md
[_return-statement_]: syntax/return_statement.md
[_shortcut-operator_]: syntax/shortcut_operator.md
[_simple-unit-expression_]: syntax/unit_expression.md
[_statement-list]: syntax/statement_list.md
[_statement-list_]: syntax/statement_list.md
[_statement_]: syntax/statement.md
[_string-literal_]: syntax/string_literal.md
[_superscript-literal_]: syntax/superscript_literal.md
[_superscript_integer_literal_]: syntax/superscript_integer_literal.md
[_switch-control-expression_]: syntax/switch_control_expression.md
[_syntax-directive_]: syntax/syntax_directive.md
[_throw-statement_]: syntax/throw_statement.md
[_try-operator_]: syntax/try_operator.md
[_tuple-literal_]: syntax/tuple_literal.md
[_type-definition_]: syntax/type_definition.md
[_type-expression_]: syntax/type_expression.md
[_type-list_]: syntax/type_list.md
[_type-member-access_]: syntax/type_member_access.md
[_type-operator]: syntax/type_operator.md
[_type-operator_]: syntax/type_operator.md
[_type-specifier_]: syntax/type_specifier.md
[_type-tuple-literal_]: syntax/type_tuple_literal.md
[_type_definition_]: syntax/type_definition.md
[_underlying_]: syntax/underlying.md
[_unit-expression_]: syntax/unit_expression.md
[_variable-definition_]: syntax/variable_definition.md
[_variable_definition_]: syntax/variable_definition.md
[_version-literal_]: syntax/version_literal.md
[_while-control-expression_]: syntax/while_control_expression.md
[_yield-statement_]: syntax/yield_statement.md
[Units and Tags]: unit_and_tags.md
