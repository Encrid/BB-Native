# src/native_beside.c

This file chooses the libraries that a copy of a module gets: only the ones the module needs.

## The libraries a module needs

The loader of each system looks for each library that a module imports.
It then looks for each library that those libraries import, and so on.
`native_give_beside` follows the same chain in the folder of the source, and links only those files beside the copy.

A folder of game binaries can hold hundreds of files. A link of each one cost about 1.5 ms at each load, for no need.
Thus a module that needs 2 of 170 libraries now gets 2 links, not 170.

1. `read_one` reads the imports of the copy of the module: `docs/intern/native_imports.c.md`. It adds each name to the names that the copy looks for.
2. `give_wanted` lists the folder of the source 1 time. It links each library whose name the copy looks for, and that the copy does not hold yet.
3. `read_one` reads the imports of each library that the pass gave, from the folder of the source.
4. The passes stop when a pass gives no library. A cycle of imports thus ends, since a library is given 1 time.

The names compare with no case on Windows and macOS, as their loaders do, for example `OpenAL32.DLL` against `openal32.dll`.
Under `NATIVE_CUT_CASE`, `same_name` also compares with case, as `native_is_library` does: `docs/intern/native_siblings.c.md`.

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
| `same_name(a, b)` | Tells if 2 names of files are the same. Windows and macOS ignore case. |
| `among(names, count, name)` | Tells if `name` is one of the first `count` names. |
| `read_one(g, folder, name)` | Reads the imports of the file `name` of `folder`, and adds each new name to the names that the copy looks for. It sets `full` if it cannot read the file, or if the names pass `NATIVE_IMPORTS`. |
| `give_wanted(g, from, folder)` | Links each library of `from` that the copy looks for and does not hold. It gives the count of the libraries it gave, and sets `full` past `NATIVE_IMPORTS` libraries. |
| `native_give_beside(from, skip, folder)` | Gives `folder` each library of `from` that the module `skip` needs. |
