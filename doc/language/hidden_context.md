# Hidden Context

## Arguments

Hidden context arguments provide a way to pass dependencies implicitly through
the call hierarchy. They reduce the need for global variables while keeping
dependencies explicit and testable.

A function implicitly requires any context arguments it uses. These
requirements propagate to its callers, unless the caller can satisfy them from
its own context. Context arguments can also be explicitly supplied at a call
site.

```rust
fn foo(x) {
    // $y is used, so foo() requires $y to be available.
    return x + $y
}

fn bar(x) {
    // $y is required by foo(), so bar() also requires $y.
    // $y is automatically and invisibly passed to foo().
    return foo(x)
}

fn qux(x, y) {
    // qux() does not require $y to be available in its context.
    // Instead, explicitly pass y as $y to bar().
    return bar(x, $y = y)
}
```

Context arguments are resolved from the current context. Explicitly supplied
arguments take precedence over implicit resolution.


## Self

`$self` is a special context argument representing the current receiver. It
allows methods to access their instance without requiring an explicit receiver
parameter in their declaration.

```rust
struct my_type {
    a <- 10.0

    fn foo() {
        // $self is implicitly provided by the method call.
        return $self.a
    }
}

o = my_type()

// o is passed to foo() as the hidden context argument $self.
print(o.foo())
```


## Context Members

Struct members can provide hidden context arguments to their methods and other
code executed in their context.

This allows an instance to carry dependencies such as allocators, loggers, or
execution contexts. Functions can then use these dependencies without requiring
them to be passed explicitly at every call site.

A context member implicitly satisfies context requirements within the
instance's methods. An explicitly declared context argument takes precedence
over a member with the same name.

Context arguments can be explicitly supplied at a call site if they are
declared in the callee's signature or if they are required by the callee but
are not satisfied by a context member.

```rust
struct my_type {
    $allocator : &std.allocator <- undefined
    x <- ""

    // Explicitly declare $allocator to require it as an argument.
    // Otherwise, the member variable would satisfy the requirement.
    fn __init__($allocator) {
        // Copy the hidden context argument into the instance member.
        $self.$allocator = $allocator
    }

    fn set(a : string) {
        // x.__assign__() requires $allocator.
        // The instance member satisfies this requirement, so set()
        // does not itself require $allocator.
        x <- a
    }
}

fn foo(s : string) {
    // Uses the $allocator passed to foo() as its fallback allocator.
    a = std.stack_allocator(4096)

    // Explicitly provide the allocator to the instance.
    b = my_type($allocator = a)

    // The string is copied using the instance's allocator.
    b.set(s)
}
```

Context members make dependencies configurable at the instance level.
Different instances can therefore use different dependencies without
changing the signatures of the methods that use them.

