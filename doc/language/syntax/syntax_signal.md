# syntax-signal

[_id_]: id.md


## Syntax

_syntax-signal_ :=
      `syntax` `signal` [_id_] `;`\
    __|__ `syntax` `signal` [_id_] `error` `;`\
    __|__ `syntax` `signal` [_id_] `critical` `;`\


## Semantics

The `syntax signal` declaration introduces a new signal keyword to the language.

 - [_id_]: The name of the signal being declared.
 - `error`: Declares the signal as an error signal. Errors must be caught using
   `catch (e)` by the caller.
 - `critical`: Declares the signal as a critical signal. Critical signals may be
   caught using `catch (c)` by the caller, otherwise it will propagate. If
   uncaught by `main()` it will trap the program.


### Normal Signals

Normal signals are signals that do not have the `error` or `critical` modifiers.
They can be used to indicate normal control flow events. The signal declaration
adds a new keyword to:
 - The `signal` statement to return a signal the caller of a function.
 - To the flow control statement to handle the signal when it is raised.

If a function signals, the caller is required to handle the signal using the
appropriate flow control clause.

`empty` is a built-in signal that represents the absence of a return value. It
is returned by an empty `return` statement.


### Error Signals

Error signals are signals declared with the `error` modifier. They represent a
recoverable error condition they are raised by the `throw` statement and must be
handled by the caller using `catch (e)` clause.


### Critical Signals

Critical signals are signals declared with the `critical` modifier. They
represent severe error conditions that may be caught using `catch (c)` by the
caller. If a critical signal is not caught in the caller, it will propagate up
the call stack.

There are two outcomes for a critical signal:
 - It is caught somewhere in the call stack by a `catch (c)` clause. This will
   follow the semantic rules defined for error signals, as-if each function in
   the call stack had handled and re-thrown the critical error. Meaning that the
   stack is properly unwound.
 - No where up the call stack is the critical signal caught. In this case the
   program is trapped at the point where the critical signal was raised. The
   program is treated as corrupted and will terminate without unwinding the
   stack.

Functions may be duplicated to handle both outcomes of a critical signal: one
version trapping the program and another version propagating the critical
signal.

Being able to handle both outcomes of a critical signal allows the programmer to
write robust code that can either recover from severe errors or safely terminate
the program when necessary. Catching for example in unit-tests, or dropping a
connection in a network server.


## Example

```rust
syntax signal my_flow;

fn bar(x) -> i32 {
    if (x > 0) {
        return x;
    } else {
        signal my_flow;
    }
}

fn qux(x) {
    if (a = bar(x)) {
        print("received value: {}", a);
    } my_flow {
        print("flow foo triggered");
    }
}
```