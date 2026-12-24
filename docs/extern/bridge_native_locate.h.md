# include/bridge_native_locate.h

This header reads the entity index.

## The entity index

`bridge_native_get_location(api, id)` gives the table in the high 32 bits and the row in the low 32 bits.
It gives `UINT64_MAX` if the index of the id is past the entity index, or if the generation is not the same.
`bridge_native_is_live(api, id)` is true if the id is not 0 and has a location. A number that is no id can have one: `docs/extern/bridge_native_value.h.md`, *An entity that is alive*.
`bridge_native_get_entity(api, table, row)` reads the id of a row from the block of the table.
A table past the last table, or a row past its rows, fails the call: `docs/extern/bridge_native_api.h.md`, *A failed check*.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_get_location` | Gives the location of an id, or `UINT64_MAX`. |
| `bridge_native_is_live` | Gives whether an id names a live entity. |
| `bridge_native_get_entity` | Gives the id of a row. |
