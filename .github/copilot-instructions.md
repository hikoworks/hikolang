# Copilot instructions

## README.md

Do not modify the README.md file automatically. It is used for people to
understand what the project is about. It is not used as a manual.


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
