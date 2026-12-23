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

## A module of no known format

If the imports of the module cannot be read, `native_give_all` gives each library of the folder: `docs/intern/native_siblings.c.md`.
That is the old way, so a module of a format that the reader does not know still loads.
A library that the module needs but that has no known format gets its link. Only the libraries it imports are then not found.

The test build of the beside rule sets `NATIVE_CUT_EVERY`. Then `NATIVE_EVERY` gives each library, as for a module of no known format.
The rule `tests/cases/rules_beside.toml` fails for that cut, because the copy holds libraries that the module does not need.

## Functions

| Function | Result |
| --- | --- |
| `same_name(a, b)` | Tells if 2 names of files are the same. Windows and macOS ignore case. |
| `among(names, count, name)` | Tells if `name` is one of the first `count` names. |
| `read_one(g, folder, name)` | Reads the imports of the file `name` of `folder`, and adds each new name to the names that the copy looks for. It gives 1 if the file has no known format. |
| `give_wanted(g, from, folder)` | Links each library of `from` that the copy looks for and does not hold. It gives the count of the libraries it gave. |
| `native_give_beside(from, skip, folder)` | Gives `folder` each library of `from` that the module `skip` needs. |
