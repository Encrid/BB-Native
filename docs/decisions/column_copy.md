# Column copy

The question: how does a module copy the cells of a span of a column, with the same API on each backend?
State: decided on 2026-12-21, by `docs/contributing/needs.md`: *8. Conclusion*.

## 0. Where it sits

BB-Wasm v0.21.0 added `BRIDGE_COLUMN_GET`, `BRIDGE_COLUMN_SET`, `BRIDGE_CELLS_GET`, `BRIDGE_CELLS_SET` and `BRIDGE_COLUMN`: `docs/decisions/column_copy.md` of BB-Wasm.
There, a walk of a column paid a call and the full checks for each cell, and the copy checks a span once.
BB-Native had no such macros. So a module that used the copy needed `#if defined(BRIDGE_MODULE_WASM)`, and one source no longer built for each backend.

## 1. The problem

- A module must build from one source for each backend: `docs/extern/bridge_module.h.md`.
- The copy must check the same conditions on each backend, and fail in the same cases.
- On BB-Native, clang inlines the check of a cell into the loop. The copy must not cost more than that walk.

## 2. What is written

```text
docs/extern/bridge_module.h.md
  "BB-Wasm has a header with the same name and the same macros. Thus one module source builds for each backend."
docs/extern/bridge_native_api.h.md, *A failed check*
```

## 3. References

- BB-Wasm, `docs/decisions/column_copy.md`, sections 3 to 7: the references, the options and the bounds of a span.
- The C standard library, `memcpy`: a copy of a block of bytes with no check.

## 4. The options

| Option | Pros | Cons |
| --- | --- | --- |
| A. The current state: no copy on BB-Native | No new code. | A module that uses the copy needs an `#if` for each backend. |
| B. The macros as a walk of `BRIDGE_GET` and `BRIDGE_SET` | Least new code. | A check for each cell, and the same macros with other checks than BB-Wasm. |
| C. The macros with one check of the span, then `memcpy` | The same checks as BB-Wasm, once for each span. One `memcpy` when the field is the whole cell. | A new header. |

## 5. Overlap

`bridge_native_check_cell`, `bridge_native_get_column` and `bridge_native_get_table_rows` already give each check of a cell. Option C uses them, and adds only the bound of the span.

## 6. The needs

| Need | A | B | C |
| --- | --- | --- | --- |
| Portable | No: one source does not build for each backend. | Yes. | Yes. |
| Fast | Yes. | No: a check for each cell. | Yes: one check for each span. |
| Minimal | Yes. | Yes. | Yes: 5 macros, the same as BB-Wasm. |
| Explicit | No: the API differs by backend. | No: the checks differ from BB-Wasm. | Yes: each check is stated in `docs/extern/bridge_native_column.h.md`. |

## 7. Tailor

BB-Native cannot check the memory of the module, as BB-Wasm checks its own memory. The buffer is the duty of the module, as for `memcpy`.
So a failed copy fails a check of `include/bridge_native_api.h`, with the same names as a failed read.

## 8. Conclusion

Option C.

| Option | The condition that brings it back |
| --- | --- |
| A | None: a module builds from one source for each backend. |
| B | None: the copy keeps the checks of BB-Wasm, once for each span. |
