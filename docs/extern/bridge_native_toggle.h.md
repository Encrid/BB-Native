# include/bridge_native_toggle.h

This header reads and turns the bits of a toggle, and walks the rows that are on.

## A bit

`bridge_native_get_toggle_column(api, c)` gives the column of a toggle in a table.
It checks the slot and the access, and for a write the write grant. Then it checks the kind, the table and the column.
That is the order of `bridge_native_check_cell`, and BB-Wasm checks in the same order. The order rule of `tests/twin/order/twin_order.h` holds both backends to it.
A failed check fails the call: `docs/extern/bridge_native_api.h.md`, *A failed check*.

`bridge_native_get_toggle_word(api, c, column)` gives the word of the column that holds the bit of a row, and checks the row too. It writes the column into `column`.
`bridge_native_is_on(api, slot, table, row)` reads the bit of a row.
`bridge_native_set_toggle(api, c, on)` sets the bit for `on`, and clears it for no `on`. It keeps the count of the rows on: *The count between barriers*.

## A walk of a toggle

`bridge_native_next_on(api, slot, table, row)`, the macro `BRIDGE_NEXT_ON(slot, table, row)`, walks the rows on.
It gives the first row from `row` whose bit is on, or the row count of the table when no row is on from there.
A walk starts at row 0, and asks again from the row after each row that it gets:

```c
uint32_t row = BRIDGE_NEXT_ON(lit, table, 0);

while (row < BRIDGE_ROWS(table)) {
    use(row);
    row = BRIDGE_NEXT_ON(lit, table, row + 1);
}
```

A `row` at or past the row count gives the row count, and it reads nothing of the column.
A kept table has 0 rows and no column, so it reads nothing behind the base that `column_base` holds for it.
Else it reads the count of the rows on, which Bridge keeps in the `uint32_t` 12 bytes before the column, as its header `bridge_abi.h` tells.

- A count of 0: it gives the row count at once, and the walk skips the table.
- A count of each row: it gives `row` with no test of a bit, and the walk reads the table as a plain column.
- Any other count: it tests the bits, 64 rows at a time, and gives the first row on. A bit past the last row does not count.

Its checks are the checks of a read of a bit.

## The count between barriers

A turn of a bit keeps the count. When the set changes the bit, it adds 1 for on and takes 1 for off, at once.
When the bit already has the value, it changes neither the bit nor the count.
So a walk agrees with the bits after each turn, in the system that turns them too.

A turn needs a term of `BRIDGE_WRITE`, and the scheduler never runs two writers of one toggle together.
So no other system writes the count meanwhile.
Bridge counts again at each barrier, and after each level for each toggle that a system of the level writes. Its count is the authority.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_get_toggle_column` | Gives the column of a toggle in a table. |
| `bridge_native_get_toggle_word` | Gives the word that holds the bit of a row. |
| `bridge_native_is_on` | Gives the bit of a row. |
| `bridge_native_set_toggle` | Sets or clears the bit of a row, and keeps the count of the rows on. |
| `bridge_native_next_on` | Gives the next row on from a row, or the row count. |
