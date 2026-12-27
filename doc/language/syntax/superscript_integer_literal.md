# superscript-integer-literal

## Syntax

_superscript-integer-literal_ := \[⁺⁻\]__?__ \[⁰-⁹\]__+__


## Semantics

An superscript integer literal is a constant value that is directly represented
in the source code.

The length of the integer literal is unlimited[1], and is passed as a string to
a literal conversion function. The conversion function is responsible for
converting the string to the appropriate integer type. The conversion function
is not specified in this document, but it is expected to be a standard library
function.

