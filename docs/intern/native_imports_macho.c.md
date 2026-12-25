# src/native_imports_macho.c

This file reads the imports of a Mach-O file, the format of a library on macOS.

## The load commands

The header of a 64-bit file has 32 bytes, and its field at offset 16 is the count of load commands.
The commands follow the header. Each one starts with its kind and its size.

These kinds name a library: `LC_LOAD_DYLIB`, `LC_LOAD_WEAK_DYLIB`, `LC_REEXPORT_DYLIB`, `LC_LAZY_LOAD_DYLIB` and `LC_LOAD_UPWARD_DYLIB`.
Their field at offset 8 is the place of the name, from the start of the command.
A name such as `@rpath/libfoo.dylib` keeps only its last part: `docs/intern/native_imports.c.md`.

A command smaller than 12 bytes, or a file that ends before the count of commands, gives 1.
Each command moves the read by at least 12 bytes, so the end of the file bounds the reads.
A command that names a library, but whose name starts outside the command, sets `full`.

## Functions

| Function | Result |
| --- | --- |
| `macho_loads(cmd)` | Tells if a kind of load command names a library. |
| `native_imports_macho(im)` | Adds the name of each library that the load commands name. It gives 1 if it cannot read each command. |
