# include/bridge_module.h

A module includes this header to use the module API of Bridge.
BB-Wasm has a header with the same name and the same macros. Thus one module source builds for each backend.
The include path picks the backend. This header pulls in `include/bridge_native.h` and maps each macro onto the table of the module.

This header pulls in the sort and the copy of a column too: `docs/extern/bridge_native_sort.h.md` and `docs/extern/bridge_native_column.h.md`.
`BRIDGE_MODULE_NATIVE` is defined, so a module can test which backend it builds for.

## The table of the module

Each copy of the library of a module holds these variables:

| Variable | Content |
| --- | --- |
| `bridge_native_self` | Not on macOS. The table of the call that runs on this thread. It is `thread_local`. |
| `bridge_native_key` | On macOS only. The thread key that holds the table of the call that runs on this thread. |
| `bridge_native_once` | On macOS only. It makes the key one time. |

`BRIDGE_MODULE` defines them. Write it one time at file scope, in one source of the module. The other sources declare them through this header.
`include/bridge_native_self.h` keeps the table of each thread, and tells why macOS uses a thread key: `docs/extern/bridge_native_self.h.md`.

`BRIDGE_FUNC(name)` defines the export `bridge_<name>`, which takes the table, and a static function with the body that follows the macro.
The export calls `bridge_native_start(api, first)`, then the body.
`bridge_native_start` sets the table of the call with `bridge_native_set_self`. Thus each call reads its own table, also on another thread.

`first` is true for `init` and for `reload`. Only these two exports set the flag `started` of the table of their instance.
A probe of the preprocessor gives `first`, and `BRIDGE_NATIVE_STARTS(name)` runs it.
`BRIDGE_NATIVE_FIRST_init` and `BRIDGE_NATIVE_FIRST_reload` add an argument. `BRIDGE_NATIVE_PICK` and `BRIDGE_NATIVE_SECOND` then pick `true` in place of `false`.

The instances of one library share its globals. The slices of a split system run at once, on the instance of the module and on its workers, and each has its own table.
A global table would be a race between the slices, so the table is of each thread: `thread_local`, or a thread key on macOS.
On macOS, an image with a thread-local variable never unloads, so a reload would keep each old image.

A native split system writes no global of its module.
A module keeps its state in the world, not in a global.

No system writes a global of its module after `init` or `reload`. On BB-Native the workers share the globals of the instance of their module. On BB-Wasm each worker has a copy from after `init`. Thus such a write gives another result on each backend.

Bridge calls `init` or `reload` before the other exports, and runs no `init` on a worker. `instance_copy` copies `started` into each worker, as BB-Wasm copies the state of the module after its `init`.
A second instance of one image that runs no `init` of its own fails `BRIDGE_NATIVE_CHECK_START`, as on BB-Wasm.

The macros reach the table through `bridge_native_get_self()`, as `BRIDGE_NATIVE_SELF`.
An export of `BRIDGE_FUNC` that runs before an `init` or a `reload` of `BRIDGE_FUNC` fails the check `BRIDGE_NATIVE_CHECK_START`.
For example, `init` came from `BRIDGE_NATIVE`. `docs/extern/bridge_native_api.h.md`, *A failed check*, tells what a failed check does.
A macro in an export of `BRIDGE_NATIVE` reads the table of the last call of `BRIDGE_FUNC` on its thread, or a null table. No table is at hand there to fail with.

## The slice of a split system

A system of `BRIDGE_RUN_SPLIT` runs in slices of each table, and a call walks the rows of its slice only: `docs/extern/bridge_native_slice.h.md`.
`BRIDGE_SLICE_FIRST(rows)` and `BRIDGE_SLICE_END(rows)` give the first row of the slice and the row past its end, for a table of `rows` rows.
In a call that does not split, the slice is all the rows: 0 and `rows`.

## The macros

| Macro | What it does on BB-Native |
| --- | --- |
| `BRIDGE_DECLARE`, `BRIDGE_COMPONENT`, `BRIDGE_DECLARE_TAG` | Call the macros of `include/bridge_native.h` with the table. They state `BRIDGE_ON_CLONE_COPY`. |
| `BRIDGE_DECLARE_NO_COPY`, `BRIDGE_COMPONENT_NO_COPY`, `BRIDGE_DECLARE_TAG_NO_COPY` | The same, with `BRIDGE_ON_CLONE_SKIP`: a copy of `clone` does not get the component. |
| `BRIDGE_DECLARE_AS`, `BRIDGE_DECLARE_TAG_AS` | The same, with `on_clone` as the last argument. |
| `BRIDGE_STATE(T, ...)`, `BRIDGE_PUT_SLOTS(slots, count)` | Call `BRIDGE_NATIVE_STATE` and `BRIDGE_NATIVE_PUT_SLOTS` with the table: they put a statement or a list of slots in the scratch arena. |
| `BRIDGE_TEXT_BYTES(text)`, `BRIDGE_AT(a, b)` | Are `BRIDGE_NATIVE_TEXT_BYTES` and `BRIDGE_NATIVE_AT`. |
| `BRIDGE_HAS_ROOM(bytes)` | Calls `bridge_native_has_room`: `docs/extern/bridge_native_entry.h.md`. |
| `BRIDGE_ADD_SYSTEM`, `BRIDGE_ADD_SYSTEM_AS`, `BRIDGE_OBSERVER` | The same. |
| `BRIDGE_SPANS(query)`, `BRIDGE_SPAN_TABLE(query, i)` | Read the spans of a query through `bridge_native_get_query`. |
| `BRIDGE_LISTED(query, i)` | Reads the id at `i` that the barrier listed for a system with a target term, through `bridge_native_get_listed`. `BRIDGE_SPANS(query)` counts the list. |
| `BRIDGE_ROWS(table)` | Calls `bridge_native_get_table_rows`. |
| `BRIDGE_SLICE_FIRST(rows)` | Calls `bridge_native_slice_first`. |
| `BRIDGE_SLICE_END(rows)` | Calls `bridge_native_slice_end`. |
| `BRIDGE_LIST_COUNT(T, list, slot, a, b)`, `BRIDGE_LIST_ROOM(T, list, slot, a, b)` | Call `bridge_native_list_count` and `bridge_native_list_room`: `docs/extern/bridge_native_list_item.h.md`. |
| `BRIDGE_LIST_GET(T, list, slot, a, b, i)`, `BRIDGE_LIST_SET(T, list, slot, a, b, i, value)` | Read or write item `i` of a list field through `bridge_native_list_item`. An item is a value, a struct too. |
| `BRIDGE_NATIVE_LIST`, `BRIDGE_NATIVE_ITEM` | Build the cell of the head of a list field, 8 bytes, and the address of an item for the macros above. |
| `BRIDGE_LIST_PUT(list, from, count)` | Sets the head of `list` in a value to `count` items of `from`, through `bridge_native_put_items`. |
| `BRIDGE_TEXT_PUT(text, bytes, len)`, `BRIDGE_TEXT_COPY(T, text, slot, a, b, to, room)` | Call `bridge_native_put_text` and `bridge_native_text_copy`. |
| `BRIDGE_RESIZE(T, list, slot, id, room)` | Calls `bridge_native_resize`: `docs/extern/bridge_native_items.h.md`, *Another room*. |
| `BRIDGE_TRIGGERS(observer)` | Reads the count of the list of an observer. |
| `BRIDGE_TRIGGER_REMOVED(observer, i)` | Tells whether trigger `i` carries the values that it removed. |
| `BRIDGE_REMOVED_HAS(observer, i, terms, count, k)`, `BRIDGE_REMOVED_GET(T, observer, i, terms, count, k)` | Read the bit of term `k`, and its value as a `T`: `docs/extern/bridge_native_removed.h.md`. |
| `BRIDGE_TRIGGER_ID(observer, i)`, `BRIDGE_TRIGGER_EVENTS(observer, i)` | Read a trigger through `bridge_native_get_trigger`. |
| `BRIDGE_SPAWN()`, `BRIDGE_DESTROY(id)`, `BRIDGE_DETACH(id, slot)` | Call the entries `spawn`, `destroy` and `detach`. |
| `BRIDGE_ATTACH(id, slot, value)` | Calls `BRIDGE_NATIVE_ATTACH`. `value` is an lvalue. |
| `BRIDGE_ATTACH_ZEROED(id, slot)` | Calls `attach` with `BRIDGE_ZEROED`. A tag takes only this attach. |
| `BRIDGE_SEND(slot, value)`, `BRIDGE_SEND_ZEROED(slot)` | Call `bridge_native_send`, or `send` with `BRIDGE_ZEROED`: `docs/extern/bridge_native_message.h.md`. |
| `BRIDGE_MESSAGES(observer)`, `BRIDGE_MESSAGE_GET(T, observer, i)` | Read the count of the messages of an observer, and value `i` as a `T`, through `bridge_native_get_message`. |
| `BRIDGE_IS_ALIVE(id)` | Calls `bridge_native_is_live`. |
| `BRIDGE_ENTITY(table, row)` | Calls `bridge_native_get_entity`. |
| `BRIDGE_LOCATION(id)` | Calls `bridge_native_get_location`. |
| `BRIDGE_LOCATION_TABLE(at)`, `BRIDGE_LOCATION_ROW(at)` | Give the high 32 bits and the low 32 bits of a location. |
| `BRIDGE_GET(T, field, slot, a, b)` | Reads a field of a cell through `bridge_native_resolve`. |
| `BRIDGE_SET(T, field, slot, a, b, value)` | Writes a field of a cell through `bridge_native_resolve`. |
| `BRIDGE_GET_ID(T, field, slot, id)` | Reads a field of the cell of an id, in a sparse set, a direct-indexed type or a singleton. |
| `BRIDGE_SET_ID(T, field, slot, id, value)` | Writes a field of the cell of an id. |
| `BRIDGE_COLUMN(T, field, slot, table, first, count)` | Gives the address of a `bridge_native_column_t` of a span: `docs/extern/bridge_native_column.h.md`. |
| `BRIDGE_COLUMN_GET(T, field, slot, table, first, count, to)`, `BRIDGE_COLUMN_SET(T, field, slot, table, first, count, from)` | Copy a field of each row of a span, through `bridge_native_column_get` and `bridge_native_column_set`, with one check. |
| `BRIDGE_CELLS_GET(T, slot, table, first, count, to)`, `BRIDGE_CELLS_SET(T, slot, table, first, count, from)` | The same for each whole cell of `T`. |
| `BRIDGE_HAS(slot, id)` | Calls `bridge_native_has`. |
| `BRIDGE_IS_ON(slot, table, row)`, `BRIDGE_SET_TOGGLE(slot, table, row, on)` | Call `bridge_native_is_on` and `bridge_native_set_toggle`. |
| `BRIDGE_NEXT_ON(slot, table, row)` | Calls `bridge_native_next_on`: `docs/extern/bridge_native_toggle.h.md`, *A walk of a toggle*. |
| `BRIDGE_COPY_GIVEN(copy)`, `BRIDGE_FIND_GIVEN(copy, key)`, `BRIDGE_GIVEN_AT(copy, at)` | Call the functions of `include/bridge_native_copy.h`. |
| `BRIDGE_COPY_DESCRIPTION(ask)`, `BRIDGE_DESCRIBED_AT(ask, at)` | Call the functions of `include/bridge_native_ask.h`. |
| `BRIDGE_FIND(name)`, `BRIDGE_FIND_INDEX(index)` | Call `bridge_native_find`: `docs/extern/bridge_native_ask.h.md`, *A slot by its name*. |
| `BRIDGE_QUEUED(to, room)` | Calls `bridge_native_copy_queued`: `docs/extern/bridge_native_ask.h.md`, *The queue of the module*. |
| `BRIDGE_HOLDERS(ask)` | Calls `bridge_native_copy_holders`: `docs/extern/bridge_native_refs.h.md`, *The holders of a target*. |
| `BRIDGE_CLONE(from, to, count)` | Calls `bridge_native_clone`: `docs/extern/bridge_native_refs.h.md`, *A clone*. |
| `BRIDGE_ALLOC(len)` | Calls the entry `alloc`. |
| `BRIDGE_COPY_TO_SHARED(at, from, len)`, `BRIDGE_COPY_FROM_SHARED(to, at, len)` | Call the functions of `include/bridge_native_shared.h`. |
| `BRIDGE_LOG(level, text, a0, a1)` | Calls `bridge_native_log`. `text` is a string literal. |
| `BRIDGE_SORT(query, T, field, slot)` | Sorts the rows of a query by a field of a scalar type: `include/bridge_native_sort.h`. |
| `BRIDGE_SORT_BY(query, compare)` | Sorts the rows of a query by a function of the module. |
| `BRIDGE_SORTED_ID(sorted, i)` | Calls `bridge_native_get_sorted`. |

`BRIDGE_GET` and `BRIDGE_SET` take the field of a scalar type only. `BRIDGE_NATIVE_SCALAR` refuses another type at the build, as the accessors of BB-Wasm do.
`BRIDGE_NATIVE_FIELD` gives the typed pointer to the field, from the packed cell.

In a table or a toggle, a cell is a table and a row, and `BRIDGE_NATIVE_AT(a, b)` packs the two for `BRIDGE_GET` and `BRIDGE_SET`.
In a sparse set or a direct-indexed type, a cell is the whole id, with its generation: `BRIDGE_GET_ID` and `BRIDGE_SET_ID` take it.
A stale id then fails the check `BRIDGE_NATIVE_CHECK_ID`, as the accessors of BB-Wasm trap. A singleton takes any id.

## The names and the twin modules

Each name of the module API is a macro in upper case. BB-Native exports a system `<x>` as `bridge_<x>`, so a function `bridge_<x>` of the API could take the name of a system.
The name of an export of `BRIDGE_FUNC` must not start with `native_`. Its export `bridge_native_<x>` could take a name of BB-Native, such as `bridge_native_started`.

The modules `twin*.c` and `twin.h` of `tests/modules` are the same bytes in BB-Native and in BB-Wasm, with the same claims on their logs.
A change of one of these files goes into both repositories.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| One header in Bridge | Bridge would know how each backend calls a module. | A third backend comes, and the two headers drift in spite of the twin modules. |
| A context in each macro | Each function of a module would hand the context on. | A module calls Bridge from a thread of its own, where no export set the table. |

## Forms that differ from BB-Wasm

The two headers have the same macros, with the same parameters. These forms differ, and each difference has a cause:

- A module of BB-Native reads the two memories through the pointers `shared_base` and `private_base` of the table. A module of BB-Wasm imports the two memories. A form for this is part of the backend.
- `BRIDGE_NATIVE_LIST` and `BRIDGE_NATIVE_ITEM` build the cell of a list and the address of an item, for the macros of the lists. `BRIDGE_LIST_ITEM` of BB-Wasm builds a `bridge_wasm_item_t`, since a wasm module cannot hold the address of a cell. Each one is a part of the macros of its own header, and no module calls it.
- BB-Native defines the macros of the declarations, the systems and the cells in this header. BB-Wasm defines them in its header `bridge_wasm.h`, which its `bridge_module.h` includes.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_start` | Calls `bridge_native_set_self` at each export. Marks the start for `init` and `reload`, and fails the check `BRIDGE_NATIVE_CHECK_START` before it. |
