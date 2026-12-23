# src/native_imports_pe.c

This file reads the imports of a PE file, the format of a library on Windows.

## The tables

The value at offset `0x3c` gives the place of the PE header. The optional header follows its file header of 20 bytes.
After the count of the data folders, entry 0 is the export table: `docs/intern/native_forwards_pe.c.md`.
Entry 1 is the import table, and entry 13 is the table of delayed imports.
The PE format names the 2 tables of imports: "Import Table" and "Delay Import Descriptor".

Each entry of the import table has 20 bytes, and its field at offset 12 is the place of the name.
An entry of the delayed table is 32 bytes long. Its field at offset 4 is the place of the name. Bit 0 of its first field marks the new form, which holds places and not addresses.

An entry of the old form gives 1, so the caller gives each library. LLD and MSVC write only the new form.
An entry of only zeros ends a table.

A place in a table is a relative virtual address. `native_pe_offset` finds the section that holds it, and gives the offset in the file.
The reader refuses more than `NATIVE_SECTIONS` sections, so a damaged count cannot make it read long.
The loader of Windows has the same limit of 96.
The page of the format states it: https://learn.microsoft.com/en-us/windows/win32/debug/pe-format

A section holds the smaller of its size in memory and its size in the file, so it does not reach into the next section.

The reader takes only the signature `PE` and the optional header of PE32+, magic `0x20b`. The targets of BB-Native are 64-bit only.

## Functions

| Function | Result |
| --- | --- |
| `native_pe_offset(f, map, rva)` | Gives the offset in the file of the place `rva`, or 0 if no section holds it. |
| `pe_names(im, map, rva, size)` | Adds the name of each entry of a table of entries of `size` bytes. It gives false if it cannot read the table, if an entry has the old form, or past `NATIVE_IMPORTS` entries. |
| `native_imports_pe(im)` | Adds the names of both tables of the PE file, and of its forwards. It gives 1 if the header is not a PE32+ header, or if a table cannot be read. |
