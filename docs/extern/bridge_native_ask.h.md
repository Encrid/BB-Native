# include/bridge_native_ask.h

This header copies the description of a type and the queue of the module into a room, and finds the slot of a type.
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

The lookup states its size in `struct_size`, as each lookup of this header does.

## A slot by its name

`bridge_native_find(api, name, name_len, index)` asks the entry `find` for the slot of a type, by its name, or by its index when `name_len` is 0.
It gives the slot, or `UINT32_MAX` (`BRIDGE_NO_SLOT` of Bridge) when the module holds no such type yet.
`BRIDGE_FIND(name)` takes the name as `BRIDGE_COMPONENT` does, and `BRIDGE_FIND_INDEX(index)` takes the index of the order of the names.
A Bridge without the entry leaves `find` unset. A call then fails `BRIDGE_NATIVE_CHECK_FIND`, since 0 is a slot, and BB-Wasm fails the load of a module that imports it.

It puts the name and the lookup in the scratch arena, then puts `scratch_used` back. A scratch arena with no room for the name fails `BRIDGE_NATIVE_CHECK_SCRATCH_FIND`. The lookup states its size in `struct_size`.

## The queue of the module

`bridge_native_copy_queued(api, to, room)` copies the changes that the module queued since the last barrier into `to`, through the entry `queued`.
It takes `room` bytes of the scratch arena for the copy, then puts `scratch_used` back. A scratch arena with no such room fails `BRIDGE_NATIVE_CHECK_SCRATCH_QUEUED`.

It gives how many bytes the changes take, and copies them only when they fit in `room`. Each change begins with a `bridge_change_t` of Bridge.
`BRIDGE_QUEUED(to, room)` calls it. A `room` of 0 asks only for the size.
A Bridge without the entry leaves `queued` unset. A call then fails `BRIDGE_NATIVE_CHECK_QUEUED`, as for `find`.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_copy_description` | Copies the description of a type, and gives its size. |
| `bridge_native_get_described` | Gives the address in the room of an offset. |
| `bridge_native_find` | Gives the slot of a type by its name or index, or `UINT32_MAX`. |
| `bridge_native_copy_queued` | Copies the queue of the module, and gives its size. |
