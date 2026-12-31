# syntax-unit-base

[_id_]: id.md
[_integer-literal_]: integer_literal.md
[_unit-expression_]: unit_expression.md
[_superscript-integer-literal_]: superscript_integer_literal.md

## Syntax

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


## Semantics

The syntax-unit declarations define units within the Hiko language, specifying
base units, derived units, prefixes, and tags for various unit domains.

 - _unit-domain_: The unit domain to which the base unit belongs.
 - _unit-name_: The name of the base unit within the specified domain.
 - [_unit-expression_]: The unit expression that represents the scalar 1.0 of
       the base unit. This may include prefixes to define the unit.
 - [_prefix-name_]: The name of the prefix used in the unit expression, if any.
 - [_prefix-value_]: The scalar value associated with the prefix (e.g., `10³` for kilo).


### Base Units

Base units are the fundamental units within a unit domain. The new base unit
becomes part of the global dimension vector. The domain-name is used to group
related units together, and determines if prefixes can be applied to units
within that domain.


### Prefixes

Prefixes define scalar multipliers that can be applied to units within a unit
domain. They allow for convenient representation of units with different
magnitudes, such as kilo (10³) or milli (10⁻³).


### Derived Units

Derived units are units that are defined in terms of other units, typically
using a unit expression. They allow for the representation of complex units that
are derived from base units, such as frequency (Hz) or speed (m/s).

Derived units that specify a domain-name are associated with that domain,
allowing the use of prefixes defined for that domain.

Derived units can also be cross-domain, combining units from different domains
to represent complex quantities, such as screen resolution (pixels per inch).
Unlike many unit systems, Hiko allows for the definition of cross-domain derived
units without them becoming unit-less.


### Tags

Tags are used to label units for specific purposes, such as boolean tagging of
types. This can be used to mark function parameters with specific tags,
requiring passed values to have those same tags.

Tags are currently mostly syntactic sugar, except they are valid for non-numeric
types as well.

```rust
syntax unit tag important;

// Is mostly equivalent to:
syntax unit base important important;
```

## Example

```rust
// All SI base and derived units can use prefixes.
syntax unit prefix k 10³ si;
syntax unit prefix m 10⁻³ si;

syntax unit base m si;
syntax unit base s si;

// kg is the base unit for the SI mass domain, represented using a space
// separated prefix and unit name.
syntax unit base k g si;

// Hz is an officially derived unit for frequency in the SI system.
syntax unit derived Hz s⁻¹ si;

// The SI convention doesn't permit attaching SI prefixes to arbitrary,
// like inch and hour, non-SI units; neither does the Hiko language.
syntax unit derived inch (2.54 cm);
syntax unit derived in (2.54 cm);
syntax unit derived h (3600.0 s);
syntax unit derived pt (inch / 72);

// The pixel (px) is a base unit for screen dimensions,
// while the pixel per inch (ppi) is a derived unit representing screen
// resolution, a cross-domain unit combining screen and length domains.
syntax unit base px screen;
syntax unit derived ppi (px / in);

syntax unit base Em font;
syntax unit derived font_size (pt / Em);
```

Here is an example of using a tag to label a unit and enforce it on a function
parameter.

```rust
// A domain+unit of the same name, used for boolean tagging of types.
syntax unit tag important;

fn example(important : bool #important) {
      ...
}

example(true #important);
```

