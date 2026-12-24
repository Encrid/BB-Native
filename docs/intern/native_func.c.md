# src/native_func.c

This file keeps the ABI entries a module defines, finds a module's exported functions, and calls them.
`docs/intern/native_inside.h.md`, *The invariant*, tells when an entry may run.

## Defining and finding

`NATIVE_ENTRY_NAMES` gives the names of the fifteen entries that Bridge defines, in the order of `enum native_entry`. `define_func` matches the name against it and keeps its pointer in the instance.
An unknown name, or another namespace, is refused by name.
`instance_get_func` looks up the symbol `bridge_` and the name, because one process has a flat symbol namespace.
It reads the first 150 bytes of the name, so 2 longer names with the same start are 1 function.
The refusal of an entry holds the first 100 bytes of its name.

## Calling

`call` records the calling thread and a jump point, runs the function, and gives the status it returned.
A failed check of the SDK jumps back to that point: `docs/intern/native_check.c.md`. `call` then gives -1 with the name of the check.
`call` keeps the jump point, the failed check and the refusal of a call around it, and gives them back when it returns.
Thus an entry that refuses in an inner call does not refuse the entries of the call around it.
Nothing catches a fault of the processor, so a native module that faults ends the process.

## Functions

| Function | Result |
| --- | --- |
| `define_func` | Keeps the pointer that answers an ABI entry. Refuses an entry the native SDK does not have. |
| `instance_get_func` | Finds an exported function once, and remembers it in a handle from `native_allocate`. Refuses when the symbol is missing. |
| `call` | Runs an exported function and gives its status, or -1 after a failed check. A call made from inside a call returns to it. |
