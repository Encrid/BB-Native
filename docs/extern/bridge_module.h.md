# include/bridge_module.h

A module includes this header to use the module API of Bridge.
BB-Wasm has a header with the same name and the same macros. Thus one module source builds for each backend.
The include path picks the backend. This header pulls in `include/bridge_native.h` and maps each macro onto the table of the module.
`BRIDGE_MODULE_NATIVE` is defined, so a module can test which backend it builds for.

## The table of the module

Each copy of the library of a module holds one variable, `bridge_native_self`: the table that Bridge gave to `init` or to `reload`.
`BRIDGE_MODULE` defines it. Write it one time at file scope, in one source of the module. The other sources declare it through this header.

`BRIDGE_FUNC(name)` defines the export `bridge_<name>`, which takes the table, and a static function with the body that follows the macro.
The export calls `bridge_native_start(api, first)`, then the body.

`first` is true for `init` and for `reload`. Only these two exports set the variable. Each other export only checks that its table is the same.
A probe of the preprocessor gives `first`, and `BRIDGE_NATIVE_STARTS(name)` runs it.
`BRIDGE_NATIVE_FIRST_init` and `BRIDGE_NATIVE_FIRST_reload` add an argument. `BRIDGE_NATIVE_PICK` and `BRIDGE_NATIVE_SECOND` then pick `true` in place of `false`.

Bridge never runs two exports of one module at the same time, and it calls `init` or `reload` before the other exports.
Thus the variable is set before each read, and no two threads write it.

The macros reach the table through `bridge_native_get_self()`, as `BRIDGE_NATIVE_SELF`.
With `NDEBUG` not defined, an `assert` stops the module in two cases:

- A macro runs before `init` or `reload` set the table, for example from an export that `BRIDGE_NATIVE` defines.
- An export of `BRIDGE_FUNC` gets a table that is not the table of `init` or of `reload`.

## The macros

| Macro | What it does on BB-Native |
| --- | --- |
| `BRIDGE_DECLARE`, `BRIDGE_COMPONENT`, `BRIDGE_DECLARE_TAG` | Call the macros of `include/bridge_native.h` with the table. |
| `BRIDGE_ADD_SYSTEM`, `BRIDGE_OBSERVER` | The same. |
| `BRIDGE_SPANS(query)`, `BRIDGE_SPAN_TABLE(query, i)` | Read the spans of a query through `bridge_native_get_query`. |
| `BRIDGE_ROWS(table)` | Calls `bridge_native_get_table_rows`. |
| `BRIDGE_TRIGGERS(observer)` | Reads the count of the list of an observer. |
| `BRIDGE_TRIGGER_ID(observer, i)`, `BRIDGE_TRIGGER_EVENTS(observer, i)` | Read a trigger through `bridge_native_get_trigger`. |
| `BRIDGE_SPAWN()`, `BRIDGE_DESTROY(id)`, `BRIDGE_DETACH(id, slot)` | Call the entries `spawn`, `destroy` and `detach`. |
| `BRIDGE_ATTACH(id, slot, value)` | Calls `BRIDGE_NATIVE_ATTACH`. `value` is an lvalue. |
| `BRIDGE_ATTACH_ZEROED(id, slot)` | Calls `attach` with `BRIDGE_ZEROED`. A tag takes only this attach. |
| `BRIDGE_IS_ALIVE(id)` | Calls `bridge_native_is_live`. |
| `BRIDGE_ENTITY(table, row)` | Calls `bridge_native_get_entity`. |
| `BRIDGE_LOCATION(id)` | Calls `bridge_native_get_location`. |
| `BRIDGE_LOCATION_TABLE(at)`, `BRIDGE_LOCATION_ROW(at)` | Give the high 32 bits and the low 32 bits of a location. |
| `BRIDGE_GET(T, field, slot, a, b)` | Reads a field of a cell through `bridge_native_resolve`. |
| `BRIDGE_SET(T, field, slot, a, b, value)` | Writes a field of a cell through `bridge_native_resolve`. |
| `BRIDGE_HAS(slot, id)` | Calls `bridge_native_has`. |
| `BRIDGE_IS_ON(slot, table, row)`, `BRIDGE_SET_TOGGLE(slot, table, row, on)` | Call `bridge_native_is_on` and `bridge_native_set_toggle`. |
| `BRIDGE_COPY_GIVEN(copy)`, `BRIDGE_FIND_GIVEN(copy, key)`, `BRIDGE_GIVEN_AT(copy, at)` | Call the functions of `include/bridge_native_copy.h`. |
| `BRIDGE_COPY_DESCRIPTION(ask)`, `BRIDGE_DESCRIBED_AT(ask, at)` | Call the functions of `include/bridge_native_ask.h`. |
| `BRIDGE_ALLOC(len)` | Calls the entry `alloc`. |
| `BRIDGE_COPY_TO_SHARED(at, from, len)`, `BRIDGE_COPY_FROM_SHARED(to, at, len)` | Call the functions of `include/bridge_native_shared.h`. |
| `BRIDGE_LOG(level, text, a0, a1)` | Calls `bridge_native_log`. `text` is a string literal. |

`BRIDGE_GET` and `BRIDGE_SET` take the field of a scalar type only. `BRIDGE_NATIVE_SCALAR` refuses another type at the build, as the accessors of BB-Wasm do.
`BRIDGE_NATIVE_FIELD` gives the typed pointer to the field.
A cell is a table and a row, or an id and 0: `BRIDGE_NATIVE_AT(a, b)` packs the two.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_start` | Sets the table for `init` and `reload`, and checks it for each other export. |
| `bridge_native_get_self` | Gives the table, and checks that it is set. |
