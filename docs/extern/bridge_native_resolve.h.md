# include/bridge_native_resolve.h

This header finds the address of a cell, and reads the entity index.
It does the steps of the accessors of BB-Wasm. Each check that traps there is an `assert` here.

## The address of a cell

`bridge_native_resolve(api, c)` gives the address of the field that `c` names.
It checks the slot, the write, and that the field fits the stride of the slot.
For a slot in a table or a toggle, it reads the column of the table, and checks the row.
For each other slot, `bridge_native_resolve_kept(api, c, kind, stride)` gives the offset:

- A singleton: its value, which must exist.
- A sparse set: the cell of the id in the index of the set, which must not be 0.
- A direct-indexed component: the cell of the id, whose bit of presence must be set.

## The entity index

`bridge_native_get_location(api, id)` gives the table in the high 32 bits and the row in the low 32 bits.
It gives `UINT64_MAX` if the index of the id is past the entity index, or if the generation is not the same.
`bridge_native_is_live(api, id)` is true if the id is not 0 and has a location.
`bridge_native_get_entity(api, table, row)` reads the id of a row from the block of the table. An `assert` checks the row.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_resolve_kept` | Gives the offset of a field of a slot that no table keeps. |
| `bridge_native_resolve` | Gives the address of a field of a cell. |
| `bridge_native_get_location` | Gives the location of an id, or `UINT64_MAX`. |
| `bridge_native_is_live` | Gives whether an id names a live entity. |
| `bridge_native_get_entity` | Gives the id of a row. |
