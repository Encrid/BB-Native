# tools/compile_one.py

This tool checks 1 source in C with the zig of the toolchain. It gives the errors and the status of the compiler.
A case claims with it that a source does not compile, as a refusal at compile time asks.

## Usage

`python tools/compile_one.py [--rows] <source> [<include folder> or -D<name>...]`

It runs `zig cc -std=c23 -c` on the source, with `-I` for each include folder. An argument that starts with `-D` goes to the compiler as it is, as a define.

The object goes to a folder of its own in the temporary folder of the build tree, which the tool deletes after.
So the tool leaves no file. zig keeps its caches in the build tree, as `inside()` of `.toolchain/tools/shared.py` sets them.
It prints what the compiler writes, and exits with the status of the compiler.

With `--rows`, it is the program of a table: `docs/contributing/tests.md`, *Tables*. It reads one row on each line of its standard input: the defines of that row, split by spaces. For each row, it compiles the source with the arguments and these defines. It prints the lines that the compiler writes and that are not empty, then `status <status of the compiler>`, then an empty line. It exits with 0 when its input ends.

It finds zig as the toolchain does, with `zig_found` of `.toolchain/tools/fetch.py` and the table `[zig]` of `.toolchain/toolchain.toml`.

## The cases

`tests/refused/name_pointer.c` gives a pointer as the name of a system. It must not compile: `docs/extern/bridge_native.h.md`, *The texts of a statement*.
`tests/refused/log_pointer.c` gives a pointer as the text of a log line. It must not compile either.
`tests/refused/name_literal.c` gives a string literal and an array of `char`, and compiles. It is the false variant.

`tests/refused/slice_cut.c` reads a slice. With one of `-DBRIDGE_NATIVE_TEST_CUT_SIZE`, `-DBRIDGE_NATIVE_TEST_CUT_EMPTY` or `-DBRIDGE_NATIVE_TEST_CUT_BOUND`, and no `-DBRIDGE_NATIVE_TEST_BUILD`, it must not compile: `docs/extern/bridge_native_slice.h.md`, *The cuts*. Each define is a row of a table. With the define and the test build, it compiles: that is the false variant of the row.

`tests/refused/inside_cut.c` reads a cut of `src/native_inside.h`. With one of `-DNATIVE_CUT_LENGTH`, `-DNATIVE_CUT_ADOPT` or `-DNATIVE_CUT_CASE`, and no `-DBRIDGE_NATIVE_TEST_BUILD`, it must not compile: `docs/intern/native_inside.h.md`. Each define is a row of a table. With the define and the test build, it compiles: that is the false variant of the row.

## Messages

| Line | Cause |
| --- | --- |
| `usage: python tools/compile_one.py [--rows] <source> [<include folder> or -D<name>...]` | No source. |
| `compile_one: zig <version> is neither fetched nor on the path` | No zig of the version of the toolchain. |
