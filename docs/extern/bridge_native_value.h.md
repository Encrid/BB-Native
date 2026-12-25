# include/bridge_native_value.h

This header reads the value of a component of a table for 1 entity, by its id.
It also tells if a text is in the arena that a module can read, and attaches a value.
`include/bridge_native.h` includes it.

## The value of 1 entity

`bridge_native_find_value(api, id, slot)` does the steps of `find_value`: https://github.com/Encrid/Bridge/blob/v0.9.0/docs/extern/bridge_abi.h.md#bridge_entity_t.
It gives 0 for an id whose generation is stale, and for an entity whose table has no column of `slot`.
It also gives 0 for an id whose index is outside the entity index. Thus a module can give it an id that it read from a component.

For a tag, it gives `BRIDGE_CARRIED`, as each reader of a place gives for a tag: https://github.com/Encrid/Bridge/blob/v0.9.0/docs/extern/bridge_abi.h.md#bridge_kind. A tag has no value, so a caller compares the place with `BRIDGE_CARRIED` before it reads.
It reads only components of a table. The readers of `docs/extern/bridge_native_kept.h.md` give the other storage.

## An entity that is alive

`bridge_native_is_alive(api, id)` tells if an id names a live entity. It does the first steps of `find_value`. The index of the id is inside the entity index, and its generation is the generation of that entry.
It gives false for an id whose generation is stale, and for an id whose index is outside the entity index. `bridge_native_find_value` tests the id with it.

Bridge gives no id with a generation of 0 or of 4294967295. An index that no entity had shows 0 in the entity index, and the index 0 does too. The index of a dead entity shows 4294967295.
Thus a number that is no id, such as 0 or 5, can give true here. `find_value` gives 0 for it, because the table 0 has no column.
`bridge_native_is_live` of `docs/extern/bridge_native_locate.h.md` also refuses the id 0.

## A text in the arena

`bridge_native_in_arena(api, at, len)` tells if `len` bytes at `at` are all in the shared arena that the module can read: https://github.com/Encrid/Bridge/blob/v0.9.0/docs/extern/bridge_abi.h.md#bridge_header_t.
It gives true when `at` is at least `arena_lo` and at most `arena_hi`, and `len` is at most `arena_hi` less `at`. So 0 bytes at `arena_hi` are in it.
It gives false for each other range, also when `at` plus `len` would wrap. A string of a component lies in the heap, not in the arena: `docs/extern/bridge_native_list.h.md`.

## A value attached

`bridge_native_attach(api, id, slot, value)` lends the bytes of a value, then calls `attach` with the slot and that offset.
The value is a `bridge_native_bytes_t`: its `bytes` and its `len`.
A `len` that is not the size of the type fails `BRIDGE_NATIVE_CHECK_SIZE`, as the attach of BB-Wasm traps: `docs/extern/bridge_native_api.h.md`, *A failed check*.
A slot past the last type reaches `attach`, and Bridge refuses it.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_find_value` | Gives where the value of a component of a table is, for 1 entity, in the shared memory, or 0. |
| `bridge_native_is_alive` | Tells if an id names a live entity, as *An entity that is alive* tells. |
| `bridge_native_in_arena` | Tells if a range is in the shared arena that the module can read, as *A text in the arena* tells. |
| `bridge_native_attach` | Lends the bytes of a value and attaches it, as *A value attached* tells. |
