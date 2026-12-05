# Enum

[_expression_]: syntax/expression.md
[_fqname_]: syntax/fqname.md
[_id_]: syntax/id.md
[_unit-expression_]: syntax/unit_expression.md
[_string-literal_]: syntax/string_literal.md

An `enum` is a built-in meta-type; it defines enum-types. An instance of an
enum-type is a value represented by one of its members. A _enum-member_ is
a unique name with a unique integral value, together with optional
annotations.

If no underlying `int[min...max]` type is specified, the compiler determines the
interval of the underlying `int` when the enum freezes. Its range is the minimum
and maximum values of all members at that point.

> [!note]
> Freezing happens when a type becomes concrete when it is being used.
> The compiler tries to be as lazy as possible to delay making types
> concrete. When a type becomes frozen the data layout of instances
> can no longer be changed.

Every enum member has a distinct integral value. It is a compilation
error for two members with different names to have the same value.

A member declaration without an explicit value receives the smallest
integral value greater than the greatest value assigned to any member.
If the enum has no members, implicit values start at zero.


### Reopening members and extending enums

If a member declaration has the same name as an existing member,
it declares that member again. If it specifies a value, that value
must equal the existing member's value. Its annotations are extended with
those of the existing member.

```rust
enum foo {   // automatically determined int[0...6]
    a        // 0
    b = 5    // 5
    c        // 6
}
```

New members can be added at any time, before and after the enum is frozen,
as long as the value of members is inside the range of the underlying integer
type, and the value has not been used yet.

```rust
// The underlying was not specified so the range can grow.
@extend
enum foo {   // int[0...7]
    d        // 7
}

// This freezes the enum, so the underlying type is now int[0...7].
tmp = foo()

@extend
enum foo {
     e = 1      // 1 was not yet used, so can be added.
}
```

A member declaration whose name matches an existing member extends that
member. Its annotations are extended with the existing member's annotations.
If it specifies a value, that value must equal the existing member's value.

```rust
@extend
enum bar {
    a = 1
    // b = 1   ERROR: values must be unique
}
```


### Exhaustive check

An enum is dense if every value in the range of its underlying integer type
is assigned to a member. Otherwise the enum is sparse.

> [!note]
> The simple case of enums are automatically dense.

A switch over an enum-type requires a default case if the enum is sparse at
the point the switch is compiled. If the enum is dense, a default case is
not required when all members are covered by cases.


## Built-in enum types

The following enum types are part of the language itself:


### void

```rust
enum .void {
    empty
}
```


### bool

```rust
enum .bool {
    @keyword false
    @keyword true
}
```


### std.error_code

Error codes that can be thrown and caught from functions.

```rust
// Simplified definition is the standard library
enum error_code : __i32 {
    empty = __i32_0
    @auto_rethrow bad_alloc
}

// Adding a new error-code
@extend
enum error_code {
    io_error
}
```




### std.effect

Effects that a function has on the system

```rust
enum effect : __i32 {
    /** This code behaves differently between elaboration and runtime. */
    phase_variant

    /** This code performs I/O operations. */
    @implies(phase_variant) io

    /** This code may cause the operating to block progress */
    blocking
}
```

#### .std.effect.phase_variant

This is a special built-in effect used by the compiler.

When `phase_variant` is not an effect of a function, then this function can
be called during elaboration as an optimization.

If `phase_variant` is an effect, then this function is by default delayed until
runtime with the following exceptions:
 - A call to this function is done during elaboration of types that are needed
   during compilation.
 - A call to this function has an explicit `@fold` annotation.


### std.unit

Units can be attached to types like a tag to do domain analysis on those types.

```rust
enum unit __i32 {
    SI
    @domain(SI, 0) s
    @domain(SI, 1) m
    @domain(SI, 2) kg
    @domain(SI, 3) A
    @domain(SI, 4) K
    @domain(SI, 5) mol
    @domain(SI, 6) cd
    @unit(0.001 kg) g 
    @unit(0.001 m) mm
    @unit(245 mm) inch 
    @unit(s⁻¹) Hz
    @unit(kg m s⁻²) N 
}

@extend
enum unit {
    screen
    @domain(screen, 0) px
}

@extend
enum unit {
    @tag my_tag
}
```



### std.operator

```rust
enum operator : __i32 {
    @suffix(2000, ++)       __post_increment__
    @prefix(3000, ++)       __increment__
    @prefix(3000, +)        __pos__
    @left(6000, +)          __add__
    @right(16000, +=)       __inplace_add__
    @right(15100, catch)    __builtin_catch__
}
```

The enum members are the functions to call when evaluating the expression
represented by the operator in the annotation.

There are several special functions that are not called but represent a special
implementation, such as `__builtin_catch__`.


