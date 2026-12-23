# src/native_imports.c

This file reads the names of the libraries that a library imports.
It reads only the bytes it needs, and runs no code of the file.

## The formats

`native_read_imports` reads the first 4 bytes, and gives the file to the reader of its format:

- `MZ` is a PE file of Windows: `docs/intern/native_imports_pe.c.md`.
- `0x7f ELF` is an ELF file of Linux: `docs/intern/native_imports_elf.c.md`.
- `0xfeedfacf` is a 64-bit Mach-O file of macOS: `docs/intern/native_imports_macho.c.md`.

A file of another format gives 1, and the caller then gives each library: `docs/intern/native_beside.c.md`.
A file that ends early gives fewer names, and never a read past its end.

`native_add_import` reads a name at a place of the file, at most `NATIVE_IMPORT_NAME` bytes.
It keeps only the part after the last `/` or `\\`, since a Mach-O name such as `@rpath/libfoo.dylib` holds a path.
It skips a name that is empty or too long, and it keeps at most `NATIVE_IMPORTS` names.

## Functions

| Function | Result |
| --- | --- |
| `native_read_at(f, at, to, len)` | Reads `len` bytes at the place `at` of `f`. It gives false if the file ends first. |
| `native_add_import(im, at)` | Adds the name at the place `at` of the file to the names of `im`. |
| `reader(magic)` | Gives the reader of the format that the first 4 bytes name, or null. |
| `native_read_imports(path, im)` | Fills `im` with the names that the file `path` imports. It gives 1 if it cannot read the file. |
