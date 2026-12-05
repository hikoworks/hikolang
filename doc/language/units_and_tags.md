# Units, Domains, and Domain Vectors

Units provide a way to associate meaning with numeric values. A value such as
`10.0` by itself says nothing about whether it represents ten meters, ten
seconds, ten kilograms, or something else. By attaching a unit to the value, the
type system can keep track of what the value represents and can check whether
operations between values are meaningful.

The unit system is based on three related concepts: **units**, **domains**, and
**domain vectors**.


## Units

A unit describes a quantity and its relationship to a base representation. For
example, the standard SI units can be declared as:

```rust
enum unit {
    @prefix(k, 10³)
    @domain si

    @prefix @base(si) s
    @prefix @base(si) m
    @prefix @base(si, kg) g
}
```

Additional units can then be defined in terms of existing units:

```rust
@extend
enum unit {
    @unit(1000 m) km
    @unit(3600.0 s) h
}
```

The declaration of `km` states that one kilometer is one thousand meters.
Similarly, `1` hour is `3600.0` seconds.

Units can be combined using multiplication, division, and integer powers.
Consequently, compound units such (force in Newton) as meters per second or
kilograms meter per second squared can be expressed directly:

```text
km/h
kg m s⁻²
```

The unit system does not need to retain these names after an expression has been
resolved. Instead, every unit expression is reduced to a scalar conversion
factor and a **domain vector**.

## Domains

A domain defines a collection of dimensions that are independent of the
dimensions in other domains.

The full SI domain, for example, contains the seven SI base dimensions:

```rust
enum unit {
    @domain si
    @prefix @base(si) s
    @prefix @base(si) m
    @prefix @base(si, kg) g
    @prefix @base(si) A
    @prefix @base(si) K
    @prefix @base(si) mol
    @prefix @base(si) cd
}
```

The positions in the domain identify dimensions. An exponent associated with a
position describes how many times that dimension occurs in a unit expression.

For example: `m` has the dimension vector: `(0,1,0,0,0,0,0)`. While: `m/s`
has: `(-1,1,0,0,0,0,0)`.

The first position represents seconds and the second represents meters, so `m/s`
contains one meter dimension and minus one second dimension.

Domains are independent. This is important because not every quantity
represented by a unit needs to belong to the same system of dimensions.

Internally however, the compiler will merge all domains into a single dimension
vector. Each dimension of each domain is assigned a unique position in the
merged vector.

For example, a screen can have its own domain:

```rust
@extend
enum unit {
    @domain screen
    @base(screen) px
}
```
> [!note]
> Multiple definitions on a enum type will merge the members, see
> [_enum_](syntax/enum_definition.md)


A screen density expressed as pixels per meter (`px/m`) then has two independent
components: `(0,-1,0,0,0,0,0,1)`

The `screen` dimension does not interact with the `SI` dimensions, even though
they are both part of the same merged dimension vector. This allows the type
system to distinguish pixels from physical length while still allowing
them to participate in ordinary unit algebra.


## Domain Vectors

A **domain vector** is the normalized representation of the dimensions belonging
to one domain.

For the SI domain: `(0,1,0,0,0,0,0)` represents length, while:
`(-1,1,0,0,0,0,0)` represents velocity.

A complete unit expression can contain vectors from multiple domains. Such an
expression is therefore represented as a collection of domain vectors.

For example: `px/inch` can be reduced to: `(0,-1,0,0,0,0,0,1)`.
Notice how`px/inch` and `px/m` are reduced to the same domain vector.

The scalar conversion factor is kept separately. Thus the complete normalized
representation consists of: conversion factor + domain vectors.

For example, `55 km/h` is converted to: `15.2778 × (-1,1,0,0,0,0,0)`.

The names `km` and `h` are no longer relevant after normalization. Only their
conversion factor and dimensions remain.


## Unit Algebra

The domain vectors make unit arithmetic straightforward.

Multiplication adds exponents: `m * s⁻¹`\
becomes: `SI(0,1,0,0,0,0,0) + SI(-1,0,0,0,0,0,0) -> SI(-1,1,0,0,0,0,0)`.

Division subtracts exponents: `m / s`\
becomes: `SI(0,1,0,0,0,0,0) - SI(1,0,0,0,0,0,0) -> SI(-1,1,0,0,0,0,0)`.

An exponent multiplies the vector: `m²`\
becomes: `SI(0, 2, 0, 0, 0, 0, 0)`

The same rules apply independently to every domain.

When every exponent in a given domain's vector hits zero, that whole domain
vector is removed from the type. This is what makes unit cancellation possible:
`m / m` becomes cancels out and therefore produces an ordinary scalar.

## Tags

Domains are not restricted to physical quantities. A domain can also be used to
give a value a nominal tag.

A tag is declared using `@tag`:

```rust
@extend
enum unit {
    @tag my_tag
}
```

A tag is a unit in its own domain with a single dimension and a conversion
factor of one. Consequently: `#my_tag` has the domain vector: `my_tag(1)`.

Tags use exactly the same algebra as other units, adding a exponent to the
domain vector. Applying the inverse tag gives an exponent of `-1`: `#-my_tag`.
The two cancel when combined: `#my_tag #-my_tag` resulting in the scalar
value.

This allows units to be used not only for physical measurements, but also as
lightweight nominal constraints on values. For example:

```rust
fn foo(flag : bool #my_tag) {
    if (flag) {   // tagged values, can still be used as scalars.
        return 42
    } else {
        return 0
    }
}

x = foo(true #my_tag)
```

The function signature of `foo()` requires an argument whose dimension contains
`my_tag(1)`, without requiring a separate runtime representation for the tag.

Because tags do not have a conversion-factor like units do, a tagged value can
still be used as a scalar. So a tagged value can be passed to a function that
does not constrain on that tag.

```rust
fn bar(flag : bool) {
  ...
}

y = bar(true #my_tag)
```

Thus physical units and nominal tags share the same underlying mechanism: both
are dimensions represented by exponents within a domain.


## Units in Types

When a unit expression is used as part of a type, its concrete unit names and
conversion factor are not significant. The expression is normalized to its
domain vectors.

For example, these values all represent the same dimension:

```rust
20.0 #(km/h)
5.0 #(m/s)
300.0 #(m/min)
```

Their scalar representations are different, but their domain vector is the
same: `(-1,1,0,0,0,0,0)`

Therefore a function declared as:

```rust
fn distance(speed : f64 #(m/s), duration : f64 #s) {
    return speed * duration
}
```

can accept a speed expressed in any compatible unit, such as kilometers per hour
or meters per second.

The unit system therefore separates two concepts that are often conflated:

* **conversion**, which determines the numeric representation of a value;
* **dimension**, which determines what kind of quantity the value represents.

Unit names are used to perform conversion, while domain vectors are used for
dimensional type checking.
