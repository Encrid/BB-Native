# src/native_imports_elf.c

This file reads the imports of an ELF file, the format of a library on Linux.

## The dynamic section

The reader takes only a 64-bit file in little-endian order, as the targets of BB-Native are.
The program headers give the segment `PT_DYNAMIC`, which holds the entries of the dynamic section.

Each entry `DT_NEEDED` names a library that the file needs. Its value is a place in the table of strings.
The entry `DT_STRTAB` gives the address of that table. After the walk, `elf_offset` finds the segment `PT_LOAD` that holds the address 1 time, and gives the offset in the file.

The reader walks only the first segment `PT_DYNAMIC`. Entries `DT_NEEDED` with no table of strings set `full`.
An entry `DT_NULL` ends the section. A section with no `DT_NULL` in its size, or that ends early, gives 1.
A file with no segment `PT_DYNAMIC` imports no library, and gives 0.

## Functions

| Function | Result |
| --- | --- |
| `elf_head(f, h, k, p)` | Reads the program header `k` into `p`: its offset, address, sizes and type. The type is 0 if it cannot read the header. |
| `elf_offset(f, h, address)` | Gives the offset in the file of an address, or 0 if no loaded segment holds it. |
| `elf_needed(im, h, dynamic)` | Adds the name of each entry `DT_NEEDED` of the dynamic segment. It gives 1 if the section has no `DT_NULL`, or if it ends early. |
| `native_imports_elf(im)` | Adds the names of the first dynamic segment. It gives 1 if the file is not a 64-bit little-endian ELF file, or if it ends early. |
