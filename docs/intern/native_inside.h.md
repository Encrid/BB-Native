# src/native_inside.h

This private header is shared by the files of the native backend.
It numbers the fifteen ABI entries, declares the backend structs, and holds `native_enter`.
The header `bridge_backend.h` of Bridge lists what Bridge asks a backend for.

## The entries and the structs

`enum native_entry` numbers the nine entries. `NATIVE_ENTRY_NAMES` in `src/native_func.c` gives their names in that order.
The structs hold the backend, an opened module, a kept function, and an instance.

The backend holds the folder of the copies and the count of its generations. A module holds its library and the path of its copy: `docs/intern/native_copy.c.md`.
A memory holds the place `ptr` and the length `len` of its block, so `instance_create` reads no byte past the block.
An instance also records the thread a call runs on, and whether an entry has refused during that call.

`native_imports_t` holds the names of the libraries that one file imports, at most `NATIVE_IMPORTS`: `docs/intern/native_imports.c.md`.
`native_given_t` holds the libraries that a copy got and the names it still looks for: `docs/intern/native_beside.c.md`.

It records the jump point of the call, and the first check that failed during it: `docs/intern/native_check.c.md`.
`NATIVE_SET_JUMP` and `NATIVE_JUMP` are `setjmp` and `longjmp` on Windows, and `_setjmp` and `_longjmp` elsewhere, which keep the signal mask as it is.
`native_end_thread` ends the thread that runs it: `ExitThread` on Windows, and `pthread_exit` elsewhere.

The defines `NATIVE_CUT_LENGTH`, `NATIVE_CUT_ADOPT` and `NATIVE_CUT_CASE` make the constants `NATIVE_LONGER`, `NATIVE_ANY_BLOCK` and `NATIVE_CASED` true, for the false of a row.
The define `NATIVE_CUT_RUN_ON` makes the constant `NATIVE_RUN_ON` true: a refused entry then answers zero and the module runs on.
The define `NATIVE_CUT_EVERY` makes the constant `NATIVE_EVERY` true: a copy then gets each library beside its module.
The define `NATIVE_CUT_SHALLOW` makes the constant `NATIVE_SHALLOW` true: a copy then gets the imports of the module, and no import of a library.
The define `NATIVE_CUT_NESTED` makes the constant `NATIVE_NESTED_LEAKS` true. Then `call` keeps the refusal of a nested call, and the outer call answers zero at each later entry.

A compile that sets one without `BRIDGE_NATIVE_TEST_BUILD` stops with `#error NATIVE_CUT_* is for the test build of BB-Native only`. Thus no build outside the tests holds a cut: the case `a cut of the backend with no test build stops the compile`. Its table tests the 8 defines, one in a row.

## The invariant

`native_enter` reaches one ABI entry on behalf of a module.
It finds the instance from the table pointer through `native_get_instance`, because the table is a member of the instance.
It answers zero when no call is running, when an entry has already refused, or when the entry is unset.
It answers zero when the caller runs on another thread, so a foreign callback reaches nothing.
Once an entry refuses, `native_enter` jumps back into `call`, as a failed check does and as BB-Wasm traps, and Bridge fails the invocation.

## Functions

| Function | Result |
| --- | --- |
| `native_get_instance` | Gives the instance of a table. |
| `native_enter` | Reaches an ABI entry, after the checks above. Gives the entry's result, or zero. |
| `native_end_thread` | Ends the thread that runs it. |
| `native_fail` and `native_tell_failed` | Declared here, given by `docs/intern/native_check.c.md`. |
| `native_allocate` | Declared here, given by `docs/intern/native_allocate.c.md`. |
| `native_fill_api` | Declared here, given by `docs/intern/native_load.c.md`. |
| `native_knows_header` and `native_take_memory` | Declared here, given by `docs/intern/native_header.c.md`. |
| `native_copies_take` | Declared here, given by `docs/intern/native_copies.c.md`. |
| `native_copy_open` and `native_copy_remove` | Declared here, given by `docs/intern/native_copy.c.md`. |
| `native_spawn` and the phase entries | Declared here, given by `docs/intern/native_phase.c.md`. |
| `native_describe`, `native_find`, `native_queued`, `native_holders` and `native_clone` | Declared here, given by `docs/intern/native_ask.c.md`. |
| `native_resize` and `native_send` | Declared here, given by `docs/intern/native_resize.c.md` and `docs/intern/native_send.c.md`. |
