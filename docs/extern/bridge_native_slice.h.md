# include/bridge_native_slice.h

This header gives the slice of the call that runs, for a system of `BRIDGE_RUN_SPLIT`: https://github.com/Encrid/Bridge/blob/v0.18.1/docs/decisions/split_systems.md.
A header of 152 bytes, `BRIDGE_HEADER_SPLIT`, holds a `bridge_slice_t` at `BRIDGE_SLICE_AT`. A header of 148 bytes has none, and the call is slice 0 of 1.

Slice `i` of `n` slices of a table of `rows` rows is the rows from `rows * i / n` to `rows * (i + 1) / n`.
Each product is of 64 bits, and the division rounds down, as Bridge does. Thus the slices of a table cover each row one time.
Bridge writes no slice that is not below its count. If a header has one, the call is slice 0 of 0, and it walks no row. Thus a fault in the header does not apply the changes of a row two times.

## The cuts

The defines `BRIDGE_NATIVE_TEST_CUT_SIZE`, `BRIDGE_NATIVE_TEST_CUT_EMPTY` and `BRIDGE_NATIVE_TEST_CUT_BOUND` make the constants `BRIDGE_NATIVE_SIZE_CUT`, `BRIDGE_NATIVE_EMPTY_CUT` and `BRIDGE_NATIVE_BOUND_CUT` true. Else these are false.
Only a test build of BB-Native sets one, and it also sets `BRIDGE_NATIVE_TEST_BUILD`.
A cut with no `BRIDGE_NATIVE_TEST_BUILD` stops the compile with `#error BRIDGE_NATIVE_TEST_CUT_* is for the test build of BB-Native only`. Thus no module sets a cut by accident: the case `a cut of the slice with no test build stops the compile`.
The tests build a module with one of them, and show that a case of the slice then fails:

- `BRIDGE_NATIVE_TEST_CUT_SIZE` reads a slice from a header of 148 bytes too.
- `BRIDGE_NATIVE_TEST_CUT_EMPTY` gives slice 0 of 1, and not 0 of 0, for a bad slice. Thus the call walks all the rows.
- `BRIDGE_NATIVE_TEST_CUT_BOUND` keeps a slice that is not below its count.

Thus each false of these cases runs this header, and not a copy of it in a test. Never set them in a module.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_get_slice` | Gives the slice of the call. A header of 148 bytes gives slice 0 of 1. A header of 152 bytes with a slice that is not below its count, or with a count of 0, gives slice 0 of 0. |
| `bridge_native_slice_first` | Gives the first row of the slice, for a table of `rows` rows. Slice 0 of 0 gives 0. |
| `bridge_native_slice_end` | Gives the row past the last row of the slice, for a table of `rows` rows. Slice 0 of 0 gives 0. |
