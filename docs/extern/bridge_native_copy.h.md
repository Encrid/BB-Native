# include/bridge_native_copy.h

This header copies the settings given before `init` into a room of the module.
BB-Wasm copies them the same way. Thus a module reads the settings with the same code on each backend.

## The copy

`bridge_given_copy_t` holds the room and the copy:

| Field | Meaning |
| --- | --- |
| `to` | The room. Align it as `bridge_given_t`. |
| `room` | The size of the room. |
| `at` | The offset of the settings in the private memory, which `bridge_native_copy_given` writes. |
| `count` | The settings in the copy, which `bridge_native_copy_given` writes. It is 0 if the room is too small. |

`bridge_native_copy_given(api, c)` copies the list and its keys and texts, and gives their size.
`bridge_native_end_given(api, last)` gives the end of the bytes of the list, from its last setting.

The offsets of the copy are the offsets of the private memory. `bridge_native_get_copied(c, at)` gives the address in the copy of such an offset.
`bridge_native_find_copied(c, key, key_len)` finds a setting of the copy by its key. It gives `nullptr` if no setting has the key.
`bridge_native_is_copied_key(c, g, key, key_len)` compares the key of one setting.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_end_given` | Gives the end of the bytes of the settings. |
| `bridge_native_copy_given` | Copies the settings into a room, and gives their size. |
| `bridge_native_get_copied` | Gives the address in the copy of an offset. |
| `bridge_native_is_copied_key` | Gives whether a setting of the copy has a key. |
| `bridge_native_find_copied` | Gives the setting of the copy with a key, or `nullptr`. |
