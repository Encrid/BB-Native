# The choices of BB-Native

The question: where does BB-Native choose a behavior that Bridge or BB-Wasm does not give, and why?
State: decided on 2026-12-21, by `docs/contributing/needs.md`: *8. Conclusion*.
The record covers 5 choices: the table of a thread, a bad header, no private memory, statics, and the files beside a module.

## 0. Where it sits

BB-Native runs a module as a library of the platform, in the process of the host.
All the instances of a library use one set of globals. The slices of one system can run on more threads at the same time.
Bridge states the contract of a backend. It does not state how a native backend keeps the table of a call, or how it reads a bad header.

A choice with no record can change with no reason. This record keeps each choice and its need.

## 1. The problem

- Each call of a module must read its own table `bridge_api_t`, also when 2 slices run at once on 2 threads.
- On macOS, an image with thread-local variables stays mapped after its library closes.
- A header of 152 bytes can hold a bad slice: an index at or past its count, or a count of 0. Bridge writes no such slice.
- `instance_create` can get no private memory. Bridge lends the private memory only to a module that imports it.
- Each native module reads its header through `private_base`. A native library has no list of imports.
- A listen server runs 2 worlds in one process, and each world loads the same module. Each instance of BB-Wasm has its own memory, so each world has its own statics.
- Each load linked each file of the folder of the module beside its copy. With 111 files beside it, a load took 117 ms on Windows.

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
readme.md, *The copies*
  "Each copy is a library of its own, with its own globals."
```

## 3. References

- Bridge, the split systems: https://github.com/Encrid/Bridge/blob/v0.18.1/docs/decisions/split_systems.md.
- BB-Wasm, `wasm_knows_header`: https://github.com/Encrid/BB-Wasm/blob/v0.21.0/src/wasm_header.c. It refuses a module that imports the private memory and gets none. It makes the instance of a module that imports no private memory.
- Bridge lends the memories that `module_list_imports` gives: https://github.com/Encrid/Bridge/blob/v0.18.1/src/module/module_instance.c.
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
| No private memory | (a) Refuse what BB-Wasm refuses: a module that imports the private memory and gets none | One verdict for one module on each backend. | None. |
| No private memory | (b) Make the instance, with a room for the header | No refusal. | The first macro reads a header that Bridge never wrote. |
| No private memory | (c) Both backends refuse each instance with no private memory | One rule. | BB-Wasm refuses a valid module that reads no header. |
| Statics | (a) A copy of the library for each image: each `module_compile` opens its own copy | Each load has its own statics, as in BB-Wasm. The copy is at load, not in a round. | A library beside the module is one library in the process. |
| Statics | (b) A copy of the library for each instance, also for each worker | Each worker has its own statics too. | A copy and an open for each worker. Bridge already forbids a write of a global in a split system. |
| Statics | (c) `dlmopen` on Linux | No copy of the file. | Linux only, and glibc gives few namespaces. |
| Statics | (d) Refuse a second instance of a module with writable statics | No copy. | It parses the sizes of the data in 3 formats, and refuses each worker and each module with a static. |
| Files beside | (a) Link each file of the folder (the state before) | A module finds each file beside its copy. | A link for each file at each load. |
| Files beside | (b) Link each library, by the suffix of the system | The loader finds each library. A load links only the libraries. | A module does not find a data file beside its copy. |
| Files beside | (c) Link the libraries that the import table of the module names | The fewest links. | A parser of 3 formats. A library that the module opens at run time is not in the table. |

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
| `module_list_imports` of `src/native_module.c` gives the private memory for each native module. Thus each native module imports it. | Explicit |
| Both backends refuse a module that imports the private memory and gets none, with the same line. Thus one module gets one verdict. | Portable |
| Through Bridge, no instance of a native module lacks the private memory. Only a direct call of `instance_create` can make that fault. | Explicit |
| No new code or setting: BB-Native already refuses that case. | Minimal |
| Each load of a module opens its own copy at a new path: `src/native_copy.c`. Thus 2 worlds have 2 sets of statics, as with BB-Wasm. | Portable |
| The copy is made at load, and a round makes no copy. | Fast |
| The workers of a split system share the image of their module. Bridge forbids a write of a global there, so a worker needs no copy. | Minimal |
| A library beside the module is one library in the process, and the readme states it. | Explicit |
| The copy gets each library beside the module, so the loader finds each one on each system. | Portable |
| A load links no file that the loader does not need. With 110 other files beside it, of which 6 are libraries, the copy gets 6 links: the case `native_give_beside-the-copy-links-the-6-libraries-of-110-files`. | Fast, Scalable |
| The suffix of the system finds a library with no parser of the formats of the images. | Minimal |

## 7. Tailor

A Wasm module states its imports, so it can import no private memory. BB-Wasm then makes its instance with no header.
A native library states no imports, and each of its macros reads the header. Thus BB-Native states the private memory for each module, and no native module is of that kind.

Windows and macOS find a file with no regard to case. So the suffix of a library beside a module, as `OpenAL32.DLL`, is compared with no case there: `src/native_siblings.c`.

## 8. Conclusion

| Choice | Chosen | The condition that brings another option back |
| --- | --- | --- |
| The table | `thread_local`, and a thread key on macOS: `include/bridge_native_self.h`. | dyld unloads an image with thread-local variables: then `thread_local` on each platform. |
| A bad header | Slice 0 of 0: `include/bridge_native_slice.h`. | Bridge writes a header with such a slice for a reason that it states. |
| No private memory | (a): `src/native_header.c` refuses a module that imports the private memory and gets none, as BB-Wasm does from its release with BB-Wasm #121. | A native module can state that it imports no private memory: then BB-Native makes its instance, as BB-Wasm does. |
| Statics | (a): a copy of the library for each image, `src/native_copy.c`. | Bridge lets a split system write a global: then (b). |
| Files beside | (b): `src/native_siblings.c`. | A module needs a file beside its copy that is not a library, for a reason that a record states: then (a). |
| The order of the refusals of an instance | The header first, then a null memory, the namespace and a second memory, in the order of the memories: `src/native_header.c`. The texts are those of BB-Wasm from BB-Wasm #121. Thus the same bad input gets the same text on both backends. | Bridge states another order for each backend. |
