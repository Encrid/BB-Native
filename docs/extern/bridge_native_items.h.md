# include/bridge_native_items.h

This header hands the items of a list to an attach, and asks Bridge for another room: https://github.com/Encrid/Bridge/blob/feat/data/docs/extern/bridge_abi.h.md#lists.

## The items of an attach

`bridge_native_put_items(api, items, count, size)` puts `count` items of `size` bytes in the scratch arena, and gives the head that hands them over.
The head has `at` at their offset and `count` at the count. An attach copies them into its change, so the scratch arena serves them only until the attach.
A scratch arena with no room for them fails `BRIDGE_NATIVE_CHECK_SCRATCH_LIST`.
`bridge_native_put_text(api, bytes, len)` does the same for the bytes of a `bridge_text_t`.

## Another room

`bridge_native_resize(api, r)` puts the `bridge_resize_t` of `r` in the scratch arena and calls the entry `resize`, then puts `scratch_used` back.
The barrier after the call moves the items. A Bridge without the entry leaves `resize` unset. A call then fails `BRIDGE_NATIVE_CHECK_RESIZE`.
With no room for the statement, the call states the offset 0, and Bridge refuses it with its own reason.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_put_items` | Puts the items of a list in the scratch arena, and gives its head. |
| `bridge_native_put_text` | Puts the bytes of a string in the scratch arena, and gives its `bridge_text_t`. |
| `bridge_native_resize` | Asks `resize` for another room of a list. |
