# include/bridge_native_describe.h

This header reads the description of a type of the world through the entry `describe`.
`include/bridge_native.h` includes it.
The entry and the layout of a description are in the header `bridge_abi.h` of Bridge: https://github.com/Encrid/Bridge/blob/v0.10.0/docs/extern/bridge_abi.h.md#describe.

## A description

`bridge_native_describe(api, name, name_len, index)` gives the description of a type, or `nullptr`.
With a `name_len` of 0, it finds the type by `index`, and reads no name. Else it finds the type by its name.
It calls `describe` 2 times: 1 time for the size, then 1 time with the room for the description.
The description stays where Bridge wrote it, in the scratch arena: a native module reads it with no copy.
It is good until the next barrier, as each byte of the scratch arena: https://github.com/Encrid/Bridge/blob/v0.10.0/docs/extern/bridge_abi.h.md#the-scratch-arena.

It gives `nullptr` in these cases:

- No type has the name, or the index is past the last type.
- The scratch arena has no room for the name, for the lookup, or for the description.

To walk each type, call it with the index 0, 1 and on, until it gives `nullptr`. The lookup states its size in `struct_size`.
Each call takes room in the scratch arena. A module that walks many types can put `scratch_used` back after it reads a description.

`bridge_native_get_private(api, at)` gives the address of an offset into the private memory.
Each offset of a description is such an offset: the name, the descriptor, the rows of the fields and of the constants, and their texts.

## The room

`bridge_native_take(api, len)` takes `len` bytes of the scratch arena, at the next multiple of 8, and counts them as used. It gives their offset, or 0 when they do not fit.
`bridge_native_ask(api, l, room)` takes `room` bytes for the description, rounded up to a multiple of 8, and the bytes of the lookup after them. Then it calls `describe`.
It writes `out` and `out_len` of `l`, and gives the result of `describe`. It gives 0 when the room does not fit.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_take` | Takes room in the scratch arena, and gives its offset, or 0. |
| `bridge_native_ask` | Calls `describe` with a room of a size, and gives its result, or 0 with no room. |
| `bridge_native_describe` | Gives the description of a type by its name or its index, or `nullptr`. |
| `bridge_native_get_private` | Gives the address of an offset into the private memory. |
