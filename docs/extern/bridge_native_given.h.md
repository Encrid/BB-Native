# include/bridge_native_given.h

This header reads the settings that Bridge gives a module before `init` and before `reload`.
`include/bridge_native.h` includes it.
The list and its layout are in the header `bridge_abi.h` of Bridge: https://github.com/Encrid/Bridge/blob/v0.11.0/docs/extern/bridge_abi.h.md#the-settings.

## The settings

Bridge writes the list into the scratch arena of the module, and the header tells where: `settings` and `setting_count`.
A native module reads the list in place, with no copy.
The list lives until the first barrier. A module that needs a setting later keeps it.

`bridge_native_get_given(api, &count)` gives the list, and writes how many settings it holds into `count`. It gives `nullptr` when the list is empty, and after the first barrier.
`bridge_native_find_given(api, key, key_len)` gives the setting with that key, or `nullptr`.
`bridge_native_is_key(api, g, key, key_len)` gives whether the setting `g` has that key. A key of 0 bytes reads no byte.

Each offset of the list is an offset into the private memory. `bridge_native_get_private(api, at)` gives its address: `docs/extern/bridge_native_describe.h.md`.
A key and a text end with no zero byte, so read them with their length.
The items of a list are `count` values of `bridge_given_value_t`, at `v.list.at`.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_get_given` | Gives the list of the settings in place, and its count. |
| `bridge_native_is_key` | Gives whether a setting has a key. |
| `bridge_native_find_given` | Gives the setting of a key, or `nullptr`. |
