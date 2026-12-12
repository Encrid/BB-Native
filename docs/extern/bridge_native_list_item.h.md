# include/bridge_native_list_item.h

This header reads and writes the items of a list field, and copies a string, through `bridge_native_place_list`: `docs/extern/bridge_native_list.h.md`.
BB-Wasm gives the same macros. Thus a module reads a list with the same code on each backend.

## The items

`bridge_native_list_item(api, c, i)` gives the address of item `i`, in the row or in the heap. The read or the write that `c` states bounds the head, as for any field.
An `i` of `room` or more fails `BRIDGE_NATIVE_CHECK_LIST`.
A system that writes the type changes the items and `count` in place, up to the room of the cell. For more room, it calls `resize`: `docs/extern/bridge_native_items.h.md`, *Another room*.

`bridge_native_list_count(api, c)` gives `count`, or `room` when `count` is past it: a count past the room reads as the room.
`bridge_native_list_room(api, c)` gives the room of the cell.

## A string

A `bridge_text_t` is a list of bytes with no room in the row. `bridge_native_text_copy(api, c, to, room)` gives the length of the string.
It copies the bytes into `to` only when they fit in `room`, so a `room` of 0 gives the length alone.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_list_count` | Gives how many items a list holds, at most its room. |
| `bridge_native_list_room` | Gives how many items fit where the items are. |
| `bridge_native_list_item` | Gives the address of an item, in the row or in the heap. |
| `bridge_native_text_copy` | Copies a string when it fits, and gives its length. |
