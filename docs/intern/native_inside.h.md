# src/native_inside.h

This private header is shared by the files of the native backend.
It numbers the fifteen ABI entries, declares the backend structs, and holds `native_enter`.
The header `bridge_backend.h` of Bridge lists what Bridge asks a backend for.

## The entries and the structs

`enum native_entry` numbers the 15 entries. `NATIVE_ENTRY_NAMES` in `src/native_func.c` gives their names in that order.
The structs hold the backend, an opened module, a kept function, and an instance.

The backend holds the folder of the copies. The count of the generations is 1 for the process, so no struct holds it.
A module holds its library and the path of its copy: `docs/intern/native_copy.c.md`.
A memory holds the place `ptr` and the length `len` of its block, so `instance_create` reads no byte past the block.
An instance also records the thread a call runs on, and whether an entry has refused during that call.

`native_imports_t` holds the names of the libraries that one file imports, at most `NATIVE_IMPORTS`: `docs/intern/native_imports.c.md`.
`native_given_t` holds the libraries that a copy got and the names it still looks for: `docs/intern/native_beside.c.md`.

It records the jump point of the call, and the first check that failed during it: `docs/intern/native_check.c.md`.
`NATIVE_SET_JUMP` and `NATIVE_JUMP` are `setjmp` and `longjmp` on Windows, and `_setjmp` and `_longjmp` elsewhere, which keep the signal mask as it is.
`native_end_thread` ends the thread that runs it: `ExitThread` on Windows, and `pthread_exit` elsewhere.

## The cuts

A cut is a define `NATIVE_CUT_*` that breaks 1 rule of the backend on purpose, for the false of a row.
The file that keeps the rule turns the define into a constant of its own, at its top. No header names a cut.
Thus a test build with a cut differs from the backend in 1 file only. The syntax tree of each other file serves both.

| Define | File | Effect |
| --- | --- | --- |
| `NATIVE_CUT_LENGTH`, `NATIVE_CUT_HEADER_SIZE` | `src/native_header.c` | `docs/intern/native_header.c.md`, *The header*. |
| `NATIVE_CUT_ADOPT` | `src/native_backend.c` | `memory_adopt` takes a null pointer. |
| `NATIVE_CUT_COPY` | `src/native_backend.c` | `backend_get_capabilities` gives no `BACKEND_COPY`, so Bridge refuses a split above 1. |
| `NATIVE_CUT_COPIED` | `src/native_instance.c` | `instance_copy` refuses each copy, so Bridge fails the load of a split above 1. |
| `NATIVE_CUT_CASE` | `src/native_siblings.c` | `native_same_name` compares with case, and Linux takes no versioned name. |
| `NATIVE_CUT_RUN_ON` | `src/native_check.c` | `native_refuse` gives 0, so the module runs on after a refused entry. |
| `NATIVE_CUT_EVERY`, `NATIVE_CUT_SHALLOW` | `src/native_beside.c` | `docs/intern/native_beside.c.md`, *When the chain cannot be followed*. |
| `NATIVE_CUT_NESTED` | `src/native_func.c` | `call` keeps the refusal of a nested call, and the outer call answers zero at each later entry. |

A compile that sets one without `NATIVE_TEST_BUILD` stops with `#error NATIVE_CUT_* is for the test build of BB-Native only`.
Thus no build outside the tests holds a cut: the case `a cut of the backend with no test build stops the compile`. Its table tests the 10 defines, one in a row.
`NATIVE_TEST_BUILD` is not the word `BRIDGE_NATIVE_TEST_BUILD` of the slice header, because each file of `src` includes that header.

## The invariant

`native_enter` reaches one ABI entry on behalf of a module.
It finds the instance from the table pointer through `native_get_instance`, because the table is a member of the instance.
It answers zero when no call is running, when an entry has already refused, or when the entry is unset.
It answers zero when the caller runs on another thread, so a foreign callback reaches nothing.
Once an entry refuses, `native_refuse` of `src/native_check.c` jumps back into `call`, as a failed check does and as BB-Wasm traps, and Bridge fails the invocation.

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
