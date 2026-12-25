# include/bridge_native_api.h

This header gives the table the backend hands a module, and the scratch arena the entries use.
`bridge_api_t` holds the entry pointers and the start of each of the two memories.

## The table and the arena

`BRIDGE_NATIVE` declares a module's exported function, named with a `bridge_` prefix and handed the table.
`BRIDGE_NATIVE_EXPORT` makes a function an export of the library: `[[gnu::dllexport]]` on Windows, and `[[gnu::visibility("default")]]` on the other systems. `BRIDGE_NATIVE` and `BRIDGE_FUNC` use it.
`BRIDGE_NATIVE_STATE` places a struct of a given type into the arena.
`bridge_native_bytes_t` holds the `bytes` and the `len` of a value, which `bridge_native_attach` lends: `docs/extern/bridge_native_value.h.md`.
Every pointer argument of an entry is an offset into that arena, which Bridge reads and bounds-checks.

## The entries

`bridge_api` holds eighteen pointers: sixteen entries and two memory bases.

The entries are `spawn` and `destroy`, `attach` and `detach`, `declare`, `add_system`, `observe`, `alloc`, `describe`, `find`, `queued`, `holders`, `clone`, `resize`, `send` and `fail`.
The bases are `shared_base`, the shared block, and `private_base`, the module's own.
`describe`, `find`, `queued`, `holders`, `clone`, `resize`, `send` and `fail` come after the two bases. Thus a module built against an older table keeps the offset of each pointer that it knows.
The flag `started` comes last. It is true after an `init` or a `reload` of `BRIDGE_FUNC` ran on this instance: `docs/extern/bridge_module.h.md`.

## A failed check

Each helper of the SDK checks what it reads and what it writes, in each build: `NDEBUG` takes no check away.
A failed check calls `bridge_native_fail`, which calls the entry `fail` with an item of `enum bridge_native_check`. `fail` never returns.

- On the thread of the call, the backend jumps back into `call` with `longjmp`. Nothing of the function runs after the check, as after a trap of BB-Wasm.
- On another thread, for example a thread that the module started, `fail` keeps the check and ends that thread. The call fails when its function returns.

`call` then gives -1, with `the module failed a check: ` and the name of the check: `docs/intern/native_check.c.md`.
Each item of `enum bridge_native_check` is the code of the same check in `include/bridge_check.h`, which BB-Wasm holds too. So a failed check gives the same text on each backend: `docs/extern/bridge_check.h.md`.
Bridge fails the system or the observer, as for a call that did not return. The host goes on.

The `longjmp` out of `fail` skips the rest of the body of the system, and of each function between the system and the check.
So a module must not hold a lock, or leave a structure half written, across a call of the API.
No code after the check frees, unlocks or finishes it.
This is the contract of a trap of BB-Wasm, which ends the call at the same place.

| Check | What failed |
| --- | --- |
| `BRIDGE_NATIVE_CHECK_SLOT` | A slot past the last type. |
| `BRIDGE_NATIVE_CHECK_WRITE` | A write of a type that the module cannot write. |
| `BRIDGE_NATIVE_CHECK_FIELD` | A field past the size of the type. |
| `BRIDGE_NATIVE_CHECK_TABLE` | A table past the last table. |
| `BRIDGE_NATIVE_CHECK_COLUMN` | A table without the type. |
| `BRIDGE_NATIVE_CHECK_ROW` | A row past the rows of the table. |
| `BRIDGE_NATIVE_CHECK_ID` | An id that is not alive: 0, past the entity index, or of another generation. |
| `BRIDGE_NATIVE_CHECK_KEPT` | An entity without the type, or a world without the singleton. |
| `BRIDGE_NATIVE_CHECK_TOGGLE` | A type that is not a toggle, for a toggle bit. |
| `BRIDGE_NATIVE_CHECK_OWNED` | A copy into the shared memory outside the owned ranges. |
| `BRIDGE_NATIVE_CHECK_ARENA` | A copy from the shared memory outside the shared arena. |
| `BRIDGE_NATIVE_CHECK_SCRATCH` | A scratch arena too small for `describe`. |
| `BRIDGE_NATIVE_CHECK_SIZE` | An attach of a value whose size is not the size of the type. |
| `BRIDGE_NATIVE_CHECK_QUERY` | A query past the last query. |
| `BRIDGE_NATIVE_CHECK_SPAN` | A span past the spans of the query. |
| `BRIDGE_NATIVE_CHECK_OBSERVER` | An observer past the last observer. |
| `BRIDGE_NATIVE_CHECK_TRIGGER` | A trigger past the triggers of the observer. |
| `BRIDGE_NATIVE_CHECK_START` | An export of `BRIDGE_FUNC` in a library where no `init` of `BRIDGE_FUNC` ran: `docs/extern/bridge_module.h.md`. |
| `BRIDGE_NATIVE_CHECK_SORT` | A scratch arena too small for the records of a sort: `docs/extern/bridge_native_sort_key.h.md`. |
| `BRIDGE_NATIVE_CHECK_SORTED` | A sorted id past the count, or a list outside the scratch arena: `docs/extern/bridge_native_sort.h.md`. |
| `BRIDGE_NATIVE_CHECK_ACCESS` | A read or a write past the row of access of the system that runs: `docs/extern/bridge_native_resolve.h.md`. |
| `BRIDGE_NATIVE_CHECK_FIND` | A call of `find` that Bridge did not set: `docs/extern/bridge_native_ask.h.md`. |
| `BRIDGE_NATIVE_CHECK_QUEUED` | A call of `queued` that Bridge did not set: `docs/extern/bridge_native_ask.h.md`, *The queue of the module*. |
| `BRIDGE_NATIVE_CHECK_SCRATCH_FIND` | A scratch arena too small for `find`: `docs/extern/bridge_native_ask.h.md`. |
| `BRIDGE_NATIVE_CHECK_SCRATCH_QUEUED` | A scratch arena too small for `queued`: `docs/extern/bridge_native_ask.h.md`, *The queue of the module*. |
| `BRIDGE_NATIVE_CHECK_HOLDERS` | A call of `holders` that Bridge did not set: `docs/extern/bridge_native_refs.h.md`, *The holders of a target*. |
| `BRIDGE_NATIVE_CHECK_CLONE` | A call of `clone` that Bridge did not set: `docs/extern/bridge_native_refs.h.md`, *A clone*. |
| `BRIDGE_NATIVE_CHECK_SCRATCH_HOLDERS` | A scratch arena too small for `holders`: `docs/extern/bridge_native_refs.h.md`, *The holders of a target*. |
| `BRIDGE_NATIVE_CHECK_SCRATCH_CLONE` | A scratch arena too small for `clone`: `docs/extern/bridge_native_refs.h.md`, *A clone*. |
| `BRIDGE_NATIVE_CHECK_RESIZE` | A call of `resize` that Bridge did not set: `docs/extern/bridge_native_items.h.md`, *Another room*. |
| `BRIDGE_NATIVE_CHECK_LIST` | An item past the room of a list: `docs/extern/bridge_native_list_item.h.md`. |
| `BRIDGE_NATIVE_CHECK_SCRATCH_LIST` | A scratch arena too small for the items of an attach: `docs/extern/bridge_native_items.h.md`. |
| `BRIDGE_NATIVE_CHECK_NO_LIST` | A field that is no list of its type: `docs/extern/bridge_native_list.h.md`. |
| `BRIDGE_NATIVE_CHECK_HEAP` | A list whose block lies outside the heap: `docs/extern/bridge_native_list.h.md`. |
| `BRIDGE_NATIVE_CHECK_SEND` | A call of `send` that Bridge did not set: `docs/extern/bridge_native_message.h.md`. |
| `BRIDGE_NATIVE_CHECK_MESSAGE` | A message past the messages of an observer: `docs/extern/bridge_native_message.h.md`. |
| `BRIDGE_NATIVE_CHECK_REMOVED` | A removed value of a trigger with none, or of a term past the terms: `docs/extern/bridge_native_removed.h.md`. |
| `BRIDGE_NATIVE_CHECK_KEY` | On macOS, the first call of `BRIDGE_FUNC` in a library found no free thread key for the table of the module: `docs/extern/bridge_module.h.md`. |
| `BRIDGE_NATIVE_CHECK_LISTED` | A listed id past the list of a query: `docs/extern/bridge_native.h.md`. |

`BRIDGE_NATIVE_CHECKS` counts the checks, 0 included. `fail` names a number past them as an unknown check.

The counts of queries and of observers come from the header: the observer slots follow the query slots, and `column_base` follows the observer slots.
Bridge writes them so, in `block_write_header`.

### The cost

The checks cost little, since `fail` never returns: the compiler keeps the reads of the header out of a loop.
`bridge_native_resolve` is always inlined. In a loop of 20 million accesses to one cell, built with `-O2` on an x86_64 Windows machine, against the code with no checks:

| Access | Without checks | With checks |
| --- | --- | --- |
| `BRIDGE_GET` of a table | 1.0 ns | 1.6 ns |
| `BRIDGE_SET` of a table | 1.9 ns | 3.0 ns |
| `BRIDGE_GET_ID` of a sparse set | 0.9 ns | 2.1 ns |
| `BRIDGE_SET_ID` of a sparse set | 3.5 ns | 3.8 ns |

The check of the generation of the id is part of the cost of `BRIDGE_GET_ID`.

## The size of the header

Bridge writes `size` of the header before the backend makes an instance.
The backend knows 2 sizes: 148 bytes, the size of `bridge_header_t`, and 152 bytes, `BRIDGE_HEADER_SPLIT` of a split system.
It refuses a header of another size with one line:

- `the header has <size> bytes, and this backend knows only a header of 148 or 152`

So a backend built for another Bridge fails the load, and never reads a field that it does not know: `docs/intern/native_instance.c.md`.
Each function of this header reads the header through `private_base`, so an instance needs a private memory. The backend refuses an instance without one:

- `the instance has no private memory, so it has no header`

The private memory holds the whole header. The backend refuses a private memory shorter than its header, before it reads `size` or the slice:

- `the private memory has <len> bytes, and its header needs <size>`

The backend takes the memories `shared` and `private` of `bridge` only, and one of each. It refuses a null memory, a memory of these names in another namespace, or a second one.
It checks the header first, then each memory in its order. BB-Wasm refuses with the same texts, in the same order:

- `cannot give a module the memory it imports: the memory '<field>' is null`
- `cannot give a module the memory it imports: the memory '<field>' is of '<ns>', not of '<namespace>'`
- `cannot give a module the memory it imports: the memory '<field>' comes 2 times`

Bridge publishes the types of a module after its `init`, so the header of the first `init` holds no type.
A read or a write of a cell in that `init` fails the check `BRIDGE_NATIVE_CHECK_SLOT`, and fails the load. A module gives first values through `BRIDGE_ATTACH`.
Each release of BB-Native names the version of Bridge and the size of the header that it needs.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_fail` | Calls `fail` with a check, and never returns. |
| `bridge_native_get_header` | Gives the header at the start of the private memory. |
| `bridge_native_get_free` | Gives where the free arena starts: the used bytes, rounded up to a multiple of 8. |
| `bridge_native_lend` | Copies bytes above the used arena without counting them, for a value an entry copies during the call, and gives their offset. Gives zero when they do not fit. |
| `bridge_native_put` | Lends the bytes, then counts them as used, and gives their offset. Gives zero when they do not fit. |

With a length of 0, `bridge_native_lend` copies nothing and gives the offset of the free arena. So `bytes` can then be a null pointer.
It calls no `memcpy` then, since `memcpy` with a null pointer is undefined also for 0 bytes: ISO/IEC 9899:2024, 7.26.1.

A lent value stays good only until the next put, since the put writes at the same free place.
So `bridge_native_attach` of `docs/extern/bridge_native_value.h.md` lends inside its body. C evaluates each argument of a call before the body runs, so a put in the argument `slot` comes before the lend.
The rule, from https://en.cppreference.com/w/c/language/eval_order, follows.
"There is a sequence point after the evaluation of all function arguments and of the function designator, and before the actual function call".

In 1 expression with 2 calls as arguments, C does not order the 2 calls. So a lend in 1 argument and a put in another can give either order.

A zero of `bridge_native_lend` reaches `attach` through `BRIDGE_NATIVE_ATTACH`, as the place of the value. Bridge then refuses the attach: `attach: the value lies outside the scratch arena`, and the call fails: https://github.com/Encrid/Bridge/blob/v0.9.0/docs/extern/bridge_abi.h.md#a-change.
