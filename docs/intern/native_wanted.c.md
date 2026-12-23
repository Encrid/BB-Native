# src/native_wanted.c

This file keeps the names of the libraries that a copy needs, for `native_give_beside`: `docs/intern/native_beside.c.md`.

## The names

Each name that an import gives goes into `wanted` 1 time. `files` holds, at the same index, the name of the file that the copy got for it.
A copy gets at most 1 file for a wanted name. Thus the files given never pass the names wanted, and need no count of their own.

The names compare with no case on Windows and macOS, as their loaders do, for example `OpenAL32.DLL` against `openal32.dll`.
Under `NATIVE_CUT_CASE`, `same_name` also compares with case, as `native_is_library` does: `docs/intern/native_siblings.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `same_name(a, b)` | Tells if 2 names of files are the same. Windows and macOS ignore case. |
| `among(names, count, name)` | Tells if `name` is one of the first `count` names. |
| `native_read_one(g, folder, name)` | Reads the imports of the file `name` of `folder`, and adds each new name to `wanted`. It sets `full` if it cannot read the file, or if the names pass `NATIVE_IMPORTS`. |
| `native_wanted_at(g, name)` | Gives the index of the wanted name that the file `name` matches and that has no file yet, or the count of the wanted names. |
