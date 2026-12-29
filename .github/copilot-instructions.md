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
