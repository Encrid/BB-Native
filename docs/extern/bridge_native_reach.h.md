# include/bridge_native_reach.h

This header tells whether an entity has a kept value, reads and turns the bits of a toggle, and reads a trigger.

## A kept value

`bridge_native_has(api, slot, id)` gives true in these cases:

- The slot is a singleton, and the singleton has a value.
- The slot is a sparse set, and the index of the set has a cell for the id.
- The slot is direct-indexed, and the bit of presence of the id is set.

It gives false for each other slot, for a slot past the last type, and for an index past the entity index.

## A toggle

`bridge_native_get_toggle_word(api, c)` gives the word of the toggled column that holds the bit of a row.
It checks that the slot is a toggle, and the row. For a write, it checks that the system changes the slot.
`bridge_native_is_on(api, slot, table, row)` reads the bit of a row.
`bridge_native_set_toggle(api, c, on)` sets the bit for `on`, and clears it for no `on`.

## A trigger

`bridge_native_get_trigger(api, observer, i)` gives the trigger `i` of the list of an observer.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_has` | Gives whether an entity has a value of a slot that no table keeps. |
| `bridge_native_get_toggle_word` | Gives the word that holds the bit of a row. |
| `bridge_native_is_on` | Gives the bit of a row. |
| `bridge_native_set_toggle` | Sets or clears the bit of a row. |
| `bridge_native_get_trigger` | Gives a trigger of an observer. |
