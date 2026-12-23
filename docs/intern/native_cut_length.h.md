# src/native_cut_length.h

This private header holds the cut `NATIVE_CUT_LENGTH` of the tests. Only `src/native_header.c` includes it.
The define `NATIVE_CUT_LENGTH` makes the constant `NATIVE_LONGER` true, for the false of a row. Else it is false.

A compile that sets a cut without `NATIVE_TEST_BUILD` stops with `#error NATIVE_CUT_* is for the test build of BB-Native only`.
Thus no build outside the tests holds a cut: the case `a cut of the backend with no test build stops the compile`. Its table tests the 3 cuts, one in a row.

Each cut is in a header of its own, `src/native_cut_length.h`, `src/native_cut_adopt.h` and `src/native_cut_case.h`.
Thus only the file that reads a cut names its define, and a test build of one cut compiles only that file again.
The rule is in `.toolchain/docs/build.py.md`, *The key of a compile*.
The test builds set `NATIVE_TEST_BUILD`, and not `BRIDGE_NATIVE_TEST_BUILD`, because each file reads that one through `include/bridge_native_slice.h`.
