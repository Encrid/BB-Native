# include/bridge_native_toggle.h

This header reads and turns the bits of a toggle, and walks the rows that are on.

## A bit

`bridge_native_get_toggle_column(api, c)` gives the column of a toggle in a table.
It checks the slot, that the slot is a toggle, the access, and the table. For a write, it checks that the module can write the slot.
A failed check fails the call: `docs/extern/bridge_native_api.h.md`, *A failed check*.

`bridge_native_get_toggle_word(api, c)` gives the word of the column that holds the bit of a row, and checks the row too.
`bridge_native_is_on(api, slot, table, row)` reads the bit of a row.
`bridge_native_set_toggle(api, c, on)` sets the bit for `on`, and clears it for no `on`.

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

It reads the count of the rows on, which Bridge keeps in the `uint32_t` 12 bytes before the column, as its header `bridge_abi.h` tells.

- A count of 0: it gives the row count at once, and the walk skips the table.
- A count of each row: it gives `row` with no test of a bit, and the walk reads the table as a plain column.
- Any other count: it tests the bits, 64 rows at a time, and gives the first row on. A bit past the last row does not count.

Bridge counts at each barrier, and after each level for each toggle that a system of the level writes.
So a system finds an exact count for the bits that ran before it. A bit that the walking system itself turns does not change the count that it walks by.
Its checks are the checks of a read of a bit.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_get_toggle_column` | Gives the column of a toggle in a table. |
| `bridge_native_get_toggle_word` | Gives the word that holds the bit of a row. |
| `bridge_native_is_on` | Gives the bit of a row. |
| `bridge_native_set_toggle` | Sets or clears the bit of a row. |
| `bridge_native_next_on` | Gives the next row on from a row, or the row count. |
