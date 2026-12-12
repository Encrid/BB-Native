# include/bridge_native.h

A native module compiles this header, beside `bridge_abi.h`, to reach Bridge through the backend's table.
It pulls in the table, the kept-storage readers, the reader of the value of 1 entity and the log, and adds the registration macros.
It also pulls in the statements from a table and the room of the changes: `docs/extern/bridge_native_entry.h.md`.
It pulls in the reader of the description of a type: `docs/extern/bridge_native_describe.h.md`.
It pulls in the reader of the settings of the module: `docs/extern/bridge_native_given.h.md`.

It pulls in the copies of the settings and of a description: `docs/extern/bridge_native_copy.h.md` and `docs/extern/bridge_native_ask.h.md`.
It pulls in the holders and the clone too: `docs/extern/bridge_native_refs.h.md`.
It pulls in the lists: `docs/extern/bridge_native_list_item.h.md`, which pulls in `docs/extern/bridge_native_list.h.md`, and `docs/extern/bridge_native_items.h.md`.

It pulls in the messages: `docs/extern/bridge_native_message.h.md`, and the removed values of a trigger: `docs/extern/bridge_native_removed.h.md`.
It pulls in the readers of the cells: `docs/extern/bridge_native_reach.h.md` and `docs/extern/bridge_native_shared.h.md`.
It pulls in the reader of the entity index: `docs/extern/bridge_native_locate.h.md`.
`include/bridge_module.h` builds the module API of Bridge on this header: `docs/extern/bridge_module.h.md`.

## The macros

`BRIDGE_NATIVE_COMPONENT` and `BRIDGE_NATIVE_DECLARE` register a component from a type and its descriptor.
`BRIDGE_NATIVE_DECLARE_TAG` registers a tag, a component that carries no bytes.

| Macro | Parameters |
| --- | --- |
| `BRIDGE_NATIVE_DECLARE` | `api`, `kind`, `name`, `T`, `on_unload`, `storage`, `on_destroy` |
| `BRIDGE_NATIVE_COMPONENT` | `api`, `name`, `T`, `on_unload`, `storage`, `on_destroy`. The kind is `BRIDGE_STRUCT`. |
| `BRIDGE_NATIVE_DECLARE_TAG` | `api`, `name`, `on_unload`, `storage`, `on_destroy`. The kind is `BRIDGE_TAG`. |
| `BRIDGE_NATIVE_DECLARE_AS`, `BRIDGE_NATIVE_DECLARE_TAG_AS` | The parameters of `BRIDGE_NATIVE_DECLARE` or `BRIDGE_NATIVE_DECLARE_TAG`, then `on_clone`. |

`T` is a type with the descriptor `T##_desc`.
The parameters `on_unload`, `storage`, `on_destroy` and `on_clone` fill the fields of `bridge_declaration_t` with the same names.

`on_clone` tells whether `clone` copies the component to each copy.
The three macros with no `on_clone` state `BRIDGE_ON_CLONE_COPY`.
`BRIDGE_NATIVE_DECLARE_NO_COPY`, `BRIDGE_NATIVE_COMPONENT_NO_COPY` and `BRIDGE_NATIVE_DECLARE_TAG_NO_COPY` take the same parameters, and state `BRIDGE_ON_CLONE_SKIP`.
A copy does not get such a component, and the source keeps it. A prefab is such a tag.

`BRIDGE_NATIVE_ADD_SYSTEM` and `BRIDGE_NATIVE_OBSERVER` register a system and an observer, with their terms, their changes and their order.

| Macro | Parameters |
| --- | --- |
| `BRIDGE_NATIVE_ADD_SYSTEM` | `api`, `name`, `phase`, `terms`, `count`, `changes`, `change_count`, `before`, `before_count` |
| `BRIDGE_NATIVE_ADD_SYSTEM_AS` | The same, then `idle` and `run` |
| `BRIDGE_NATIVE_OBSERVER` | `api`, `name`, `events`, `terms`, `count`, `changes`, `change_count`, `before`, `before_count` |

They fill every field of the statement. `struct_size` is the size of the statement, so Bridge reads the layout that the module was built with.

`BRIDGE_NATIVE_ADD_SYSTEM` states `BRIDGE_IDLE_RUN` and `BRIDGE_RUN_SHARED`. `BRIDGE_NATIVE_ADD_SYSTEM_AS` takes them: an item of `enum bridge_idle` and one of `enum bridge_run`.
`before` holds the slots of the systems of the module that run before this one, and `before_count` tells how many. For an observer, they are observers.
`BRIDGE_NATIVE_PUT_SLOTS(api, slots, count)` calls `bridge_native_put_slots`: `docs/extern/bridge_native_entry.h.md`.
The two macros stage their changes and `before` with it.

## The texts of a statement

Each text of a statement is a string literal or an array of `char`: `name`, `phase`, and the descriptor `T##_desc`.
`BRIDGE_NATIVE_TEXT_BYTES(text)` gives its bytes with no final zero, from `sizeof`.
A pointer has the size of a pointer, and not of its text. So a pointer stops the build, with the error of an array of a negative size.
The check is a `_Generic` on `&(text)`. Only an array of `char` gives a pointer to an array of the size of the text.

Each macro stages its statement in the arena, then reaches the matching entry.
`BRIDGE_NATIVE_ATTACH` lends a value and attaches it by slot, through `bridge_native_attach`.
Its argument `slot` can put or declare, for example `BRIDGE_NATIVE_COMPONENT(...)`: the lend comes after it, `docs/extern/bridge_native_api.h.md`.

## The value of an attach

`value` of `BRIDGE_NATIVE_ATTACH` is the component itself, and not a pointer to it.
The macro lends `sizeof(value)` bytes, and `attach` gives Bridge only their place.
Bridge reads the size of the type of the slot from that place. So a pointer lends the bytes of the pointer, and Bridge reads past them.

Neither the macro nor Bridge can test it. The macro knows the slot and not its type, and the call has no length.
An attach takes `BRIDGE_CHANGE_BYTES` of the size of its value from `changes_left`, as the header `bridge_abi.h` of Bridge gives it: https://github.com/Encrid/Bridge/blob/v0.9.0/docs/extern/bridge_abi.h.md#bridge_header_t.
`docs/extern/bridge_native_api.h.md` describes the arena.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_get_query` | Gives a query's spans, as the last barrier left them. A query past the last fails `BRIDGE_NATIVE_CHECK_QUERY`. |
| `bridge_native_get_span` | Gives span `i` of a query, from the private base. An `i` past the count of spans fails `BRIDGE_NATIVE_CHECK_SPAN`. |
| `bridge_native_get_listed` | Gives id `i` of the list of a system with a target term, from the private base. Its count is the count of spans. An `i` past it fails `BRIDGE_NATIVE_CHECK_LISTED`. |
| `bridge_native_get_rows` | Gives the row count of the table of a span, from the table directory in the shared memory. |
| `bridge_native_get_block` | Gives the ids of the rows of the table of a span, from the shared memory: the id of row `r` is entry `r`. |

A span holds only the id of a table. Bridge writes the row count and the block of each table once, in its table directory, at each barrier: https://github.com/Encrid/Bridge/blob/v0.9.0/docs/extern/bridge_abi.h.md#spans.
