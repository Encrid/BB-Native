# src/native_imports.c

This file reads the names of the libraries that a library imports.
It reads only the bytes it needs, and runs no code of the file.

## The formats

`native_read_imports` reads the first 4 bytes, and gives the file to the reader of its format:

- `MZ` is a PE file of Windows: `docs/intern/native_imports_pe.c.md`.
- `0x7f ELF` is an ELF file of Linux: `docs/intern/native_imports_elf.c.md`.
- `0xfeedfacf` is a 64-bit Mach-O file of macOS: `docs/intern/native_imports_macho.c.md`.

A file of another format gives 1, and the caller then gives each library: `docs/intern/native_beside.c.md`.
A file that ends before the reader has all it needs also gives 1. The reads use `docs/intern/native_read.c.md`, and never read past the end.
On Windows, `open_read` turns the path from UTF-8 into wide characters for `_wfopen`, as mosl does for its own calls.
Thus a folder with a name that is not ASCII still reads.

`native_add_import` reads a name at a place of the file, at most `NATIVE_IMPORT_NAME` bytes.
A name must end with a zero byte in those bytes.
It keeps only the part after the last `/` or `\\`, since a Mach-O name such as `@rpath/libfoo.dylib` holds a path.

It sets `full` for a place of 0, which no section held, for a name with no end, and for an empty last part.
It also sets `full` for a byte above 0x7f. The systems compare such a name by more than its bytes: PE names have a code page, and macOS folds more letters.
It also sets `full` past `NATIVE_IMPORTS` names. Then `native_read_imports` gives 1, so no needed name is lost.

## Functions

| Function | Result |
| --- | --- |
| `native_add_import(im, at)` | Adds the name at the place `at` of the file to the names of `im`, or sets `full`. |
| `reader(magic)` | Gives the reader of the format that the first 4 bytes name, or null. |
| `open_read(path)` | Opens the file of a UTF-8 path to read it. |
| `native_read_imports(path, im)` | Fills `im` with the names that the file `path` imports. It gives 1 if it cannot read the file. |
