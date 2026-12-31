# syntax-effect

[_id_]: id.md
[_effect-list_]: effect_list.md

## Syntax

_syntax-effect_ := `syntax` `effect` [_id_] __(__ `implies` `(` [_effect-list_] `)` __)?__ `;`

## Semantics

The `syntax effect` declaration introduces a new effect in the language.

 - [_id_]: The name of the effect being declared.
 - [_effect-list_]: A list of effects modifications that are implied by this
       effect.

If the `implies` clause is omitted, the effect does not imply any other effects.


## Example

```rust
syntax effect foo;
syntax effect bar implies (+foo);

fn foo() @effect(+bar) {
    ...
}

fn main() {
    @effect(!foo) {
        foo();  // ERROR: effect `+foo` implied by `+bar` is not allowed here.
    }
}
```
