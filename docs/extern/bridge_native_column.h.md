# include/bridge_native_column.h

This header gives the copy of a column span: the rows from `first` to `first + count` of one table, in the column of one slot.
The macros `BRIDGE_COLUMN_GET` and `BRIDGE_COLUMN_SET` copy a field of each cell, and `BRIDGE_CELLS_GET` and `BRIDGE_CELLS_SET` copy each whole cell: `docs/extern/bridge_module.h.md`.
BB-Wasm gives the same macros, with the same arguments and checks. The decision is `docs/decisions/column_copy.md`.

## Types

| Type | Content |
| --- | --- |
| `bridge_native_column_t` | A span: `slot`, `table`, `first`, `count`, and the `field` and the `width` of the bytes to copy from each cell. |

## The checks

`bridge_native_column` checks the span once, before the copy writes a byte. A check that fails calls `bridge_native_fail`, as a read of one cell does: `docs/extern/bridge_native_api.h.md`, *A failed check*.
The checks run in the order of the table, and the first that fails gives the check. BB-Wasm checks in the same order.

| Condition | Check |
| --- | --- |
| The slot is not below the count of the declared types. | `BRIDGE_NATIVE_CHECK_SLOT` |
| The terms of the system that runs do not grant the read of a copy out, or the write of a copy in. | `BRIDGE_NATIVE_CHECK_ACCESS` |
| A copy in names a type outside the write grant of the module. | `BRIDGE_NATIVE_CHECK_WRITE` |
| `field + width` is more than the stride of the type, as a sum of 64 bits. | `BRIDGE_NATIVE_CHECK_FIELD` |
| The type is not a table or a toggle, so it has no column. This check comes before the table: `docs/decisions/column_copy.md`, *7. Tailor*. | `BRIDGE_NATIVE_CHECK_COLUMN` |
| The table is past the last table. | `BRIDGE_NATIVE_CHECK_TABLE` |
| The table has no column of the type. | `BRIDGE_NATIVE_CHECK_COLUMN` |
| `first + count` is more than the row count, as a sum of 64 bits. A count of 0 copies nothing. | `BRIDGE_NATIVE_CHECK_ROW` |

The memory of the module is not checked. `to` and `from` must hold `count` packed values of `width` bytes.
A count of 0 returns after the checks, and copies nothing. The copy is a `memmove`, so `to` or `from` may overlap the shared memory.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_column` | Checks a span, and gives the address of its first byte in the shared memory and the stride of the type. |
| `bridge_native_column_get` | Copies the span into `to`. A field as wide as the stride makes one `memmove`, and another field one `memmove` for each row. It writes `count` times `width` bytes, and no other byte. |
| `bridge_native_column_set` | Copies `from` into the span, in the same way. It writes the field of each row of the span, and no other byte. |
