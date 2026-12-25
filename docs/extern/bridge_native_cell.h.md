# include/bridge_native_cell.h

This header gives the cell of a field, and reads the lists of the header of the module.
`include/bridge_native_resolve.h` and `include/bridge_native_shared.h` build on it.

## A cell

`bridge_native_cell_t` names one field of one cell:

| Field | Meaning |
| --- | --- |
| `ab` | The table and the row, packed. For a slot that no table keeps, the whole id. |
| `slot` | The slot of the component. |
| `field` | The offset of the field in the value. |
| `width` | The size of the field. |
| `store` | True for a write. The slot must then be in the changes of the system. |

`BRIDGE_NATIVE_AT(a, b)` packs `a` into the high 32 bits and `b` into the low 32 bits.

## The lists

The header of the module gives each list as an offset. A list in the private memory is `own`, and a list in the shared memory is `shared`.

`bridge_native_get_own(api, list, i)` and `bridge_native_get_shared(api, list, i)` read the entry `i` of a list of 32-bit words.
`bridge_native_get_table_rows(api, table)` reads the rows of a table. A table past the last fails `BRIDGE_NATIVE_CHECK_TABLE`.

`bridge_native_is_present(api, base, index)` reads the bit of an index in the presence bits of a direct-indexed component. The base must not be 0.
`bridge_native_get_column(api, slot, table)` gives the offset of the column of a slot in a table. A table without the column fails `BRIDGE_NATIVE_CHECK_COLUMN`.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_get_own` | Gives a word of a list of the private memory. |
| `bridge_native_get_shared` | Gives a word of a list of the shared memory. |
| `bridge_native_get_table_rows` | Gives the rows of a table. |
| `bridge_native_is_present` | Gives whether a direct-indexed component has a value for an index. |
| `bridge_native_get_column` | Gives the column of a slot in a table. |
