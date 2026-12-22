# The choices of BB-Native

The question: where does BB-Native choose a behavior that Bridge or BB-Wasm does not give, and why?
State: decided on 2026-12-21, by `docs/contributing/needs.md`: *8. Conclusion*.
The record covers 3 choices: the table of each thread, a bad header of 152 bytes, and an instance with no private memory.

## 0. Where it sits

BB-Native runs a module as a library of the platform, in the process of the host.
All the instances of a library use one set of globals. The slices of one system can run on more threads at the same time.
Bridge states the contract of a backend. It does not state how a native backend keeps the table of a call, or how it reads a bad header.

A choice with no record can change with no reason. This record keeps each choice and its need.

## 1. The problem

- Each call of a module must read its own table `bridge_api_t`, also when 2 slices run at once on 2 threads.
- On macOS, an image with thread-local variables stays mapped after its library closes.
- A header of 152 bytes can hold a bad slice: an index at or past its count, or a count of 0. Bridge writes no such slice.
- BB-Wasm makes an instance with no private memory for a module that does not import it. Each native module reads its header through `private_base`.

## 2. What is written

```text
https://github.com/Encrid/Bridge/blob/v0.18.1/docs/decisions/split_systems.md?plain=1#L128
  "A native split system writes no global of its module."
https://github.com/Encrid/Bridge/blob/v0.18.1/docs/decisions/split_systems.md?plain=1#L129
  "Each state of one call that a backend keeps for a module, as the api of the call, is thread-local or passed in."
docs/extern/bridge_native_self.h.md, *The table on macOS*
  "On macOS, dyld never unloads an image that has thread-local variables."
docs/extern/bridge_native_slice.h.md
  "Thus a fault in the header does not apply the changes of a row two times."
docs/extern/bridge_native_api.h.md
  "Each function of this header reads the header through private_base, so an instance needs a private memory."
```

## 3. References

- Bridge, the split systems: https://github.com/Encrid/Bridge/blob/v0.18.1/docs/decisions/split_systems.md.
- BB-Wasm makes an instance with no private memory when the module does not import it: https://github.com/Encrid/BB-Wasm/blob/v0.20.1/src/wasm_header.c.
- C23, `thread_local`: ISO/IEC 9899:2024, the storage-class specifiers.
- POSIX, `pthread_key_create`: https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_key_create.html.

## 4. The options

| Choice | Option | Pros | Cons |
| --- | --- | --- | --- |
| The table | A plain global (the state before split systems) | Simple. | 2 slices at once read the table of the other slice. |
| The table | `thread_local` on each platform | Plain C23. | On macOS, each image stays mapped, and each hot reload keeps one more image. |
| The table | A thread key on each platform | One path. | More code, and a key can fail on each platform. |
| The table | `thread_local`, and a thread key on macOS | Each image unloads, and each slice reads its own table. | 2 paths. |
| The table | Pass the table to each macro | No state of each thread. | Each macro of `include/bridge_module.h` gets one more argument. |
| A bad header | Slice 0 of 1: all the rows | The earlier fallback. | Each slice with the fault walks all the rows, so a row changes 2 times. |
| A bad header | Slice 0 of 0: no row | A fault changes no row. | The system does no work in that call. |
| No private memory | Make the instance, as BB-Wasm does | The same as BB-Wasm. | The first macro reads a null header. |
| No private memory | Refuse the instance with one line | The fault shows at once. | Different from BB-Wasm. |

## 5. Overlap

Bridge states the rules of a split system, and BB-Native follows them. This record adds only the choices of BB-Native.
The documents of the headers tell each behavior. This record tells why.

## 6. The needs

| Choice | Need |
| --- | --- |
| The table is `thread_local`, so each slice reads its own table. | Deterministic |
| On macOS, a thread key holds the table, so a reload unloads the old image. | Minimal, Scalable |
| The macros take no table, so a module author learns no more API. | Minimal |
| A bad slice in a header of 152 bytes walks no row. Thus no row changes 2 times. | Deterministic, Explicit |
| A native module always imports the private memory: `module_list_imports` gives it. An instance with none is a fault of the caller. | Explicit |
| The refusal gives one line, which `docs/extern/bridge_native_api.h.md` quotes. | Explicit |

## 7. Tailor

A Wasm module states its imports, so BB-Wasm can know that a module reads no private memory.
A native library states no imports, and each of its macros reads the header. Thus BB-Native refuses where BB-Wasm makes the instance.

## 8. Conclusion

| Choice | Chosen | The condition that brings another option back |
| --- | --- | --- |
| The table | `thread_local`, and a thread key on macOS: `include/bridge_native_self.h`. | dyld unloads an image with thread-local variables: then `thread_local` on each platform. |
| A bad header | Slice 0 of 0: `include/bridge_native_slice.h`. | Bridge writes a header with such a slice for a reason that it states. |
| No private memory | Refuse the instance: `src/native_instance.c`. | A native module can state that it reads no private memory. |
