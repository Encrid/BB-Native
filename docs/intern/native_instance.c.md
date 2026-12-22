# src/native_instance.c

This file makes and frees a module instance.
An instance carries the entry table, the two memory bases, and the functions found in it.

## The checks

`instance_create` finds the memory `private` by its field only, as BB-Wasm does, and gives it to `native_knows_header`.
Then it gives each memory to `native_take_memory`: `docs/intern/native_header.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `instance_create` | Takes an instance from `native_allocate`, fills its table, and points it at the shared and private memory. It refuses a bad input in the order of `docs/intern/native_header.c.md`. |
| `instance_destroy` | Frees the functions found in the instance, then the instance. |
| `instance_copy` | Copies the flag `started` of the table of `from` into `to`, and gives 0. Thus a worker passes `BRIDGE_NATIVE_CHECK_START` as the instance of its module does. The globals are already shared: `docs/intern/native_backend.c.md`. |
