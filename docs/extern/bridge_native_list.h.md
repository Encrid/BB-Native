# include/bridge_native_list.h

This header finds where the items of a list field are, by the steps that Bridge gives: https://github.com/Encrid/Bridge/blob/feat/data/docs/extern/bridge_abi.h.md#the-cells-of-a-list.
BB-Wasm takes the same steps in its accessors. Thus one rule bounds a list in each backend.

## Where the items are

A list field begins with a `bridge_items_t` head: `at` and `count`. In a row, Bridge writes `at` 0 and never reads it.
Where the items are and their room lie in a cell of the shared memory that only a barrier writes. So a module that writes its row reaches no block but its own.

`bridge_native_place_list(api, c)` takes the steps, and fails a check at each step that fails:

1. It resolves the cell of the head, 8 bytes, as `bridge_native_resolve` does. The grant of the system bounds it.
2. `bridge_native_find_list` reads the record of the slot from `lists` of the header. It finds the list whose `field` is the field of `c`.
   A slot with no record, or a field that is no list of it, fails `BRIDGE_NATIVE_CHECK_NO_LIST`.
3. `bridge_native_list_index` gives the index of the entity. A table or a toggle reads the id from `blocks`.
   A kept type takes the id of `c`, and a singleton takes 0. The index is the low 32 bits of the id.
4. It reads `at` and `room` from the cell of the list and the index. It reads `count` from the row, bounded by `room`.
5. With `at` at 0, the items follow the head in the row. Else the block must lie between `heap_lo` and `heap_hi`.
   A block of `room` items that does not fails `BRIDGE_NATIVE_CHECK_HEAP`.

It gives a `bridge_native_place_t`: `items`, where the items begin in the shared memory, `count`, `room`, and `item`, the size of an item from the record.

## Types

| Type | Fields |
| --- | --- |
| `bridge_native_place_t` | `items`, `count`, `room`, `item` |

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_find_list` | Gives the place of a list field in the record of its slot. |
| `bridge_native_list_index` | Gives the index of the cells of an entity, or 0 for a singleton. |
| `bridge_native_place_list` | Gives where the items of a list field are, their count and their room. |
