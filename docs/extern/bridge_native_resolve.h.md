# include/bridge_native_resolve.h

This header finds the address of a cell.
It does the steps of the accessors of BB-Wasm. Each check that traps there fails the call here: `docs/extern/bridge_native_api.h.md`, *A failed check*.

## The address of a cell

`bridge_native_resolve(api, c)` gives the address of the field that `c` names. It is always inlined, for the cost.
`bridge_native_check_cell(api, c)` checks 4 conditions in this order: the slot, the access of the system that runs, the write grant, and the field.
The field must fit the stride of the slot. It gives the first failed check, or 0.

While a system or an observer runs, `access` of the header points at its row of access: a byte for each slot.
A read needs `BRIDGE_READ` or more there, and a write needs `BRIDGE_WRITE`. Else the check `BRIDGE_NATIVE_CHECK_ACCESS` fails.
While no system runs, `access` is 0, and only the grant counts. BB-Wasm traps at the same place.

For a slot in a table or a toggle, `bridge_native_resolve_row(api, c, stride)` reads the column of the table, and checks the row.
For each other slot, `bridge_native_resolve_kept(api, c, kind, stride)` gives the offset, or 0:

- A singleton: its value, which must exist. The cell can hold any id.
- A sparse set: the cell of the id in the index of the set, which must not be 0.
- A direct-indexed component: the cell of the id, whose bit of presence must be set.
- A message: no cell, thus the offset is 0.

For a sparse set, a direct-indexed component and a message, the cell holds the whole id. An id that is not alive fails `BRIDGE_NATIVE_CHECK_ID`.
A number that is no id can pass this check: `docs/extern/bridge_native_value.h.md`, *An entity that is alive*. Its offset is then 0.
An offset of 0 fails `BRIDGE_NATIVE_CHECK_KEPT`.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_resolve_kept` | Gives the offset of a field of a slot that no table keeps, or 0. |
| `bridge_native_resolve_row` | Gives the offset of a field of a row. |
| `bridge_native_check_cell` | Gives the check that the slot, the write, the access or the field fails, or 0. |
| `bridge_native_resolve` | Gives the address of a field of a cell. |
