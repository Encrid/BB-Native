# src/native_beside.c

This file chooses the libraries that a copy of a module gets: only the ones the module needs.

## The libraries a module needs

The loader of each system looks for each library that a module imports.
It then looks for each library that those libraries import, and so on.
`native_give_beside` follows the import tables and the forwards in the folder of the source.
It links only those files beside the copy.

A folder of game binaries can hold hundreds of files. A link of each one cost about 1.5 ms at each load, for no need.
Thus a module that needs 2 of 170 libraries now gets 2 links, not 170.

1. `native_read_one` reads the imports of the copy of the module: `docs/intern/native_imports.c.md`. It adds each name to `wanted`: `docs/intern/native_wanted.c.md`.
2. `give_wanted` lists the folder of the source 1 time. It links each library whose name the copy looks for, and that the copy does not hold yet.
3. `read_given` reads the imports of each new library that a pass gave, from the folder of the source.
4. The passes stop when a pass gives no library, or when `full` is set. A cycle of imports thus ends, since a library is given 1 time.

## When the chain cannot be followed

In some cases `native_give_all` gives each library of the folder, as the old way did: `docs/intern/native_siblings.c.md`.
It does so when the imports of the module, or of a library that the module needs, cannot be read.
Examples are a format that the readers do not know, a universal Mach-O file, and an ELF file of 32 bits.
It also does so when a list passes `NATIVE_IMPORTS` names, or when there is no memory for the lists.
Thus such a module still loads. A library that the chain already gave is skipped, so its link stays.

A module can load a library at run time, by `LoadLibrary` or `dlopen` with a path relative to itself.
No import names such a library, so the copy does not get it. Such a module must find it by a whole path.

The test build of the beside rule sets `NATIVE_CUT_EVERY`. Then `NATIVE_EVERY` gives each library, as for a module of no known format.
The rule `tests/cases/rules_beside.toml` fails for that cut, because the copy holds libraries that the module does not need.
Its second cut sets `NATIVE_CUT_SHALLOW`, so `NATIVE_SHALLOW` follows no import of a library. The rule then fails, because the copy lacks a library that the module needs.

## Functions

| Function | Result |
| --- | --- |
| `give_wanted(g, from, folder)` | Links each library of `from` that the copy looks for and does not hold. It gives the count of the libraries it gave. |
| `read_given(g, from)` | Reads the imports of each given library that it did not read yet. |
| `native_give_beside(from, skip, folder)` | Gives `folder` each library of `from` that the module `skip` needs. |
