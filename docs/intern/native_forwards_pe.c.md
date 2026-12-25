# src/native_forwards_pe.c

This file reads the forwards of the exports of a PE file, and adds the suffix that the loader of Windows adds.

## The forwards

A DLL can give a function of another DLL as its own. The entry of the function then holds a text, for example `b.open`, and the loader loads `b.dll`.
Microsoft names it "Forwarder RVA": the place of the function lies inside the export table. https://learn.microsoft.com/en-us/windows/win32/debug/pe-format#export-address-table

`native_pe_forwards` finds the table of functions, and `add_forwards` reads each entry. An entry whose place is inside the export table is a forward, and its library is added 1 time.
A module that imports no forwarded function gets the library too. It costs 1 link, and the load needs no more knowledge.

The name of the library ends at the last dot of the text. If the name holds one more dot or a slash, the reader gives up, so the caller gives each library.
It also gives up past `NATIVE_FORWARDS` forwards. Each forward costs some reads, so this limit bounds the time of a damaged or strange file.

## The suffix

The loader of Windows adds `.dll` to a name that holds no dot. `native_add_suffix` does the same with the last name of the list.

## The cuts

`NATIVE_CUT_FORWARD` makes `NATIVE_NO_FORWARD`, which reads no forward. `NATIVE_CUT_BARE` makes `NATIVE_BARE`, which adds no suffix.
The rows `forward` and `bare` of `tests/cases/rules_beside.toml` claim that the beside rule fails for them.

## Functions

| Function | Result |
| --- | --- |
| `native_add_suffix(im)` | Adds `.dll` to the last name if it holds no dot. It sets `full` if the name is too long. |
| `add_forward(im, at)` | Adds the library of the forward at the offset `at`, if the list does not hold it. It gives false if the text cannot be followed. |
| `add_forwards(im, map, at, count)` | Adds the library of each forward among the `count` functions at the offset `at`. It gives false if it cannot follow one, or past `NATIVE_FORWARDS`. |
| `native_pe_forwards(im, map)` | Adds the library of each forward of the export table of `map`. It gives true if there is no table, and false if it cannot read one. |
