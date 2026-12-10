# include/bridge_native_shared.h

This header copies bytes between the module and the shared memory.

## The checks

`bridge_native_is_owned(api, at, len)` gives whether the bytes are in one range that the module owns.
The list of the owned ranges starts with its count, then holds the start and the length of each range.
`bridge_native_copy_to_shared(api, at, from, len)` writes `len` bytes at `at`. Bytes that the module does not own fail `BRIDGE_NATIVE_CHECK_OWNED`.
`bridge_native_copy_from_shared(api, to, at, len)` reads `len` bytes at `at`. Bytes outside the arena fail `BRIDGE_NATIVE_CHECK_ARENA`.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_is_owned` | Gives whether the module owns a range of the shared memory. |
| `bridge_native_copy_to_shared` | Copies bytes to the shared memory. |
| `bridge_native_copy_from_shared` | Copies bytes from the shared memory. |
