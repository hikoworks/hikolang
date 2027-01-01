# Compilation Order

## Determining Build Directory

 - Use the `--source-dir` option if provided to specify the build directory.
 - If no `--source-dir` option is provides, search for a `.hkdeps` directory,
   starting from the current directory and moving up the directory tree until
   found or reaching the root. If found, use the directory containing `.hkdeps`
   as the build directory.
 - If no `.hkdeps` directory is found, look for a `.git` directory, starting
   from the current directory and moving up the directory tree until found or
   reaching the root. If found, use the directory containing `.git` as the build
   directory.
 - If no `.hkdeps` or `.git` directory is found, use the current directory as
   the build directory.
 - The compiler will create the `.hkdeps` directory in the build directory if it
   does not already exist. Even if there are no dependencies pulled in by the
   project.


## Prologue Scan

 - Search all `.hkm` (HiKo module) source files in the current repository.
 - Ignore non-source files and directories that start with a dot `.`, such as
   `.git` or `.hkdeps`.
 - Parse the prologue of each source file to gather module information, imports,
   and other metadata.
 - Then recursively import git repositories into the `.hkdeps` directory, and
   parse the prologues of the source files in those repositories.
 - Every module is part of a package, within the repository it belongs to. Based
   on the fqname (fully qualified name) of the module and package.
 - If a package appears multiple times in different repositories, the compiler
   will choose the one with the highest version number, or if the same version
   exists, based on alphabetical order of the repository names. Packages and
   their modules that are not selected will be ignored during compilation.
 - Build guards are evaluated to determine whether a source file or module
   should be included in the compilation process. It is possible that multiple
   source files may implement the same module, build guards resolve which ONE of
   the source file will be compiled.
 - imports on modules work in two different ways:
   * Within a package modules can import each other.
   * Modules outside the package can only import a package as a whole. This will
     make all modules within the imported package available for use.
 - Compilation order is determined based on the dependencies between modules,
   ensuring that each module is compiled only after all of its dependencies have
   been compiled. The order is deterministic, ties are resolved based on the
   alphabetical order of module names.


## Parsing

 - The parser will read the source files and generate an abstract syntax tree
   (AST) for each file, in compilation order.
 - During parsing there there are `syntax` directives that influence the parser
   behavior, introducing operators, adding keywords, or modifying the grammar in
   other ways. Immediately after parsing a `syntax` directive, the parser will
   update its behavior according to the directive.
 - The state created by `syntax` directives is maintained throughout the parsing
   process and affects subsequent parsing of the source files. This means that
   the parser will see duplicate `syntax` directives, which should be checked if
   they are redundant or conflicting. When they are redundant, they can be
   ignored. When they are conflicting, an error should be reported.


## Elaboration

 - In compilation order, the elaborator will process each module's top-level
   statements, such as type declarations, function definitions, and other
   constructs.
 - The compiler will JIT compile each statement and execute it immediately; file
   level statements are expected to have all its operands available for constant
   evaluation.
 - If the statement resolves in creating a new named binding, such as a type,
   function or global variable, in a shared symbol table, it will be immediately
   available for subsequent statements within the same module or subsequent
   modules that depend on it.
 - It is possible for multiple modules to modify the same named binding. This is
   expected behavior and the final value of the binding will depend on the
   compilation order and the specific modifications made by each module; but
   each module will only be executed once during the compilation process.
 - Under the as-if rule, the compiler can cache the symbol table of a package
   and its dependencies, reusing it for subsequent compilations as long as the
   dependencies have not changed.
 - Functions and type definitions are only elaborated when they are first
   required, either by a subsequent statement within the same module or by a
   dependent module.
 - When a type or function is elaborated the statements in the definition are
   JIT-executed in the same way as file-level statements. This will result in
   declarations to be added to the symbol table of the type or function itself.
   For a function this results in a value, for type this results in a type
   object.


## Compilation

 - The compiler determines which functions are required in the executable
   (program or library). Such as `main()` or any other functions
   explicitly exported to a library.
 - The compiler will try to JIT-execute statements, expressions and
   subexpressions as they are encountered; when the operands are available for
   constant evaluation. This is needed to determine types and function
   signatures during compilation; added bonus is constant folding of
   expressions. This triggers secondary-elaboration of any dependent functions
   and types.
 - Short-circuit evaluation is applied where possible, for example in logical
   AND and OR expressions, but also type conversions which results in a known
   type. This allows all types to be inferred during compilation.
 - If during the constant evaluation of an expression, it results in the
   `phase_variant` effect, and the expression does not carry the `@fold`
   attribute the compiler will revert the evaluation and treat it as a run-time
   expression.
 - It is expected that a large number of (partial) function specializations will
   be generated during compilation, as the compiler encounters different sets of
   constant operands (including types) for the same function.
 - The rest of the statements, expressions and subexpressions that cannot be
   evaluated at compile-time will be treated as run-time code.
 - (Partial) function specializations will be deduplicated.


## Code Generation

 - The compiler generates code for the required functions and types, using the
   run-time code and constant data that was left in the compilation process.
 - An executable (program or library) is produced by linking the generated code
   for the required functions and types along with any necessary runtime support
   and external libraries.
