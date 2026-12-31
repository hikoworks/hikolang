# Copilot instructions

## Documentation

The documentation of the language is located in:
 - `doc/language/syntax.md` - A summary of the language syntax as a large
   EBNF-style overview.
 - `doc/language/syntax/*.md` - Individual files covering specific aspects of
   the language syntax (linked from syntax.md).
 - `doc/language/compilation_order.md` - Describes the compilation order and
   elaboration process of the language.
 - `doc/language/*.md` - Other documentation files related to the language.


## C++ Validation

For C++ changes, run the platform's lint preset to run clang-tidy, in addition
to the relevant build and tests. The lint build checks only files being
compiled; use `--clean-first` when a full-tree clang-tidy check is needed.

## README.md

Do not modify the README.md file automatically. It is used for people to
understand what the project is about. It is not used as a manual.

## Building on Windows

From the repository root in PowerShell, initialize the Visual Studio x64
developer environment and run the Debug build and unit tests directly:

```powershell
& $env:ComSpec /c 'call "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 >nul && cmake --preset=x64-windows && cmake --build --preset=x64-windows-dbg --parallel 1 && out\build\x64-windows\Debug\hktests-dbg.exe'
```

Adjust the Visual Studio path for the installed edition and version. CMake,
Ninja, Clang, and Python 3.9 or newer must be available; the initial configure
also requires the vcpkg submodule and may download dependencies. Keep the
`VsDevCmd.bat` call and CMake commands in the same `cmd.exe` process when
using PowerShell, since environment changes do not persist between tool calls.

To run clang-tidy through the lint configuration:

```powershell
& $env:ComSpec /c 'call "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 >nul && cmake --preset=x64-windows-lint && cmake --build --preset=x64-windows-lint-dbg --parallel 1'
```

The lint build runs clang-tidy only for files being compiled; use
`--clean-first` on the build command to check all files again. Running the
test executable directly does not perform CTest's additional output check for
the `parser_quiet_diagnostics` test.

## Building on macOS

On this Apple Silicon Mac, from the repository root, configure and build the
Debug preset, then run the unit tests directly:

```sh
cmake --preset=arm64-osx &&
cmake --build --preset=arm64-osx-dbg --parallel 2 &&
out/build/arm64-osx/Debug/hktests-dbg
```

CMake, Ninja, Apple Clang, Python 3.9 or newer, and the vcpkg submodule are
required. The first configure may download dependencies. Direct execution does
not perform CTest's additional output check for `parser_quiet_diagnostics`.

To build with clang-tidy, use the lint preset. On this Mac, Homebrew's
`clang-tidy` is available at `/usr/local/bin/clang-tidy` on `PATH`:

```sh
cmake --preset=arm64-osx-lint &&
cmake --build --preset=arm64-osx-lint-dbg --parallel 2
```

The lint build runs clang-tidy only for files being compiled; use
`--clean-first` on the build command to check all files again.

## Parser and AST

Put each parser and each AST node in its own `.cpp` and `.hpp` files.

## Tests

Keep test setup, function calls, and assertions inline in each test case.
Avoid shared helper functions when they only reduce repetition and the inline
test remains clear.

## Vertical spacing

- Separate namespace-level declarations and definitions with one blank line.
- Separate consecutive functions and test cases with one blank line.
- Put a blank line before comments that introduce a new logical phase or
  section of a function.
- Separate a block of setup code, the operation, and a result check when those
  phases are visibly distinct.
- Use blank lines to separate alternative branches of a control-flow statement
  when the branches are multi-line or have distinct responsibilities.
- Do not add blank lines inside tightly related sequences of assignments,
  declarations, calls, or assertions.
- Do not put extra blank lines at the start or end of a namespace, function,
  block, or test case.
- Keep namespace closures explicit, such as `} // namespace hk`, and do not
  insert a blank line before the closure.

## Comments

- Use Doxygen-style `/** ... */` comments for public classes, public member
  functions, type aliases, enum values, and documented API behavior.
- Use Doxygen tags consistently: `@tparam` for template parameters, `@param`
  for parameters, `@return` for return values, and `@note` for important usage
  constraints or caveats.
- Keep Doxygen comments close to the declaration they document. Wrap prose
  naturally; do not pad comments or add decorative separators.
- Use `//` comments for implementation rationale, non-obvious state transitions,
  and brief explanations of otherwise easy-to-misread branches or assertions.
- Explain intent or "why" rather than restating the adjacent code. Prefer no
  comment when the code already states the action clearly.
- Place a comment before the code it explains. Use a trailing `//` comment only
  for a short, specific clarification that cannot be placed clearly above the
  line.
- In tests, add comments only for setup, grouped assertions, or expected
  behavior that is not obvious from the test name and calls.
- Comment closing namespace braces with `// namespace <name>`; for nested
  anonymous namespaces, use `} // namespace` when there is no namespace name.
