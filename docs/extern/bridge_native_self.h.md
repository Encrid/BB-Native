# include/bridge_native_self.h

This header keeps a table for each thread: the table of the call that the thread runs. `include/bridge_module.h` includes it: `docs/extern/bridge_module.h.md`.
A split system runs its slices on more than one thread at the same time, so each thread has its own table.

## The table on macOS

On macOS, dyld never unloads an image that has thread-local variables.
A `thread_local` table would thus keep each image of a module mapped after its unload or its reload. Each hot reload would then keep one more image.
On macOS, the table is in a thread key of `pthread_key_create`, and the image holds no thread-local variable.
`pthread_getspecific` reads a register of the thread, so it is not slower than a `thread_local` variable.

`pthread_once` makes the key one time, at the first call of `BRIDGE_FUNC` in the library.
If no key is free, that call fails the check `BRIDGE_NATIVE_CHECK_KEY`.
`BRIDGE_MODULE` exports `bridge_native_key`. Before `module_destroy` closes the library, it deletes the key: `docs/intern/native_module.c.md`.

A module that has its own thread-local variables stays mapped on macOS until the process ends.
Then an open of the same path gives the old image, with its old state. Thus BB-Native opens each image at a path that does not repeat: `docs/intern/native_copy.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_make_key` | On macOS only. Makes the key, and sets `bridge_native_key.made` if it was made. |
| `bridge_native_set_self` | Sets the table of the call on this thread. On macOS, it first makes the key one time, and fails the check `BRIDGE_NATIVE_CHECK_KEY` with no key. |
| `bridge_native_get_self` | Gives the table of the call on this thread, or a null table before the first call. |

## Types

| Type | Content |
| --- | --- |
| `bridge_native_key_t` | On macOS only. The field `key` is the thread key. The field `made` is true if `pthread_key_create` made it. |

## Macros

| Macro | Content |
| --- | --- |
| `BRIDGE_NATIVE_SELF_STATE` | The definitions of the variables of this header, which `BRIDGE_MODULE` writes. |
