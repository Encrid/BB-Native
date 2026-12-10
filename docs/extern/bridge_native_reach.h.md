# include/bridge_native_reach.h

This header tells whether an entity has a component, reads and turns the bits of a toggle, and reads a trigger.

## A component of an entity

`bridge_native_has(api, slot, id)` gives true in these cases:

- The slot is a singleton, and the singleton has a value. The id does not count.
- The id names a live entity, the slot is in a table or a toggle, and the table of the entity has its column. A tag counts.
- The id names a live entity, the slot is a sparse set, and the index of the set has a cell for the id.
- The id names a live entity, the slot is direct-indexed, and the bit of presence of the id is set.

It gives false for a slot past the last type, for the id 0, for a stale id and for a destroyed entity.
For a toggle, it tells whether the entity has the component, and not whether its bit is on.

## A toggle

`bridge_native_get_toggle_word(api, c)` gives the word of the toggled column that holds the bit of a row.
It checks the slot, that the slot is a toggle, the table and the row. For a write, it checks that the module can write the slot.
A failed check fails the call: `docs/extern/bridge_native_api.h.md`, *A failed check*.
`bridge_native_is_on(api, slot, table, row)` reads the bit of a row.
`bridge_native_set_toggle(api, c, on)` sets the bit for `on`, and clears it for no `on`.

## A trigger

`bridge_native_get_trigger(api, observer, i)` gives the trigger `i` of the list of an observer. A trigger past the count fails `BRIDGE_NATIVE_CHECK_TRIGGER`.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_has` | Gives whether an entity has a component, in each storage kind. |
| `bridge_native_get_toggle_word` | Gives the word that holds the bit of a row. |
| `bridge_native_is_on` | Gives the bit of a row. |
| `bridge_native_set_toggle` | Sets or clears the bit of a row. |
| `bridge_native_get_trigger` | Gives a trigger of an observer. |
