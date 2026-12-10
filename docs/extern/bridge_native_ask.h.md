# include/bridge_native_ask.h

This header copies the description of a type into a room of the module.
BB-Wasm copies it the same way. Thus a module reads a description with the same code on each backend.

## The question

`bridge_ask_t` holds the question and the room:

| Field | Meaning |
| --- | --- |
| `name` | The name of the type. |
| `name_len` | The bytes of the name. With 0, the type is found by `index`. |
| `index` | The index of the type in the order of the names. |
| `to` | The room. Align it as `bridge_description_t`. |
| `room` | The size of the room. |
| `out` | The offset where Bridge wrote the description, which `bridge_native_copy_description` writes. |

`bridge_native_copy_description(api, a)` gives the size of the description, or 0 if no type matches.
A scratch arena with no room for the name or for the room fails `BRIDGE_NATIVE_CHECK_SCRATCH`.
It copies the description only if it fits the room. Then it puts `scratch_used` back, so the call keeps no room of the scratch arena.
The offsets of the description are offsets of the private memory. `bridge_native_get_described(a, at)` gives the address in the room of such an offset.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_copy_description` | Copies the description of a type, and gives its size. |
| `bridge_native_get_described` | Gives the address in the room of an offset. |
