# src/native_siblings.c

This file gives the folder of a copy the libraries of the folder of the source.
`docs/intern/native_beside.c.md` chooses which libraries it gives.

## The files beside

`native_give_one` makes a hard link of 1 library in the folder of the copy with `os_file_link` of mosl.
`native_give_all` gives each library of the folder but the module itself. It is for a module whose imports cannot be read.

A hard link needs no right of an administrator. A move onto the file of the source gives the source a new file, and the link keeps the old bytes.
So a tool replaces a library beside a module by a move, while the module is loaded. A write in place would change the bytes of the loaded copy.

If the system refuses the link, for example on 2 volumes, `native_give_one` copies the library.
If the folder of the copy already holds the name, `native_give_one` leaves it. A copy onto a link would write into the source.
Thus the assets of a folder, which can be large, are never linked or copied.

`native_is_library` takes a name that ends with `.dll` on Windows, `.dylib` on macOS, or `.so` on Linux. On Linux it also takes a name that holds `.so.`, for a versioned name.
`same_suffix` compares the suffix with no case on Windows and macOS, since their loaders ignore case, for example in `OpenAL32.DLL`. Linux compares it as it is.

The test build `bridge_native_cased` sets `NATIVE_CUT_CASE`, so `NATIVE_CASED` of `src/native_inside.h` makes it compare with case: the false of the case of the upper-case suffix.
A subfolder, a file that is not a library, and a library that cannot be linked or copied are skipped. The load then tells if the module needs one of them.

## Functions

| Function | Result |
| --- | --- |
| `same_suffix(end, suffix)` | Tells if `end` is `suffix`, with no regard to case on Windows and macOS. |
| `native_is_library(name)` | Tells if `name` is a library of the system, as *The files beside* tells. |
| `native_give_one(from, folder, name)` | Links, or copies, the file `name` of `from` into `folder`. It gives true if it did. |
| `native_give_all(from, skip, folder)` | Gives `folder` each library of `from` but `skip`. |
