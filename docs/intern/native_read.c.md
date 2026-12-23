# src/native_read.c

This file reads bytes at a place of a file, for the readers of imports: `docs/intern/native_imports.c.md`.

## The place

`seek` moves to a place of 64 bits. On Windows it calls `_fseeki64`, since a `long` there has 32 bits. Elsewhere `fseek` takes a `long` of 64 bits.
A place past the most that the system takes turns negative, and the seek fails.
Then `native_read_some` reads nothing, so a damaged place never reads the bytes of another place.

## Functions

| Function | Result |
| --- | --- |
| `seek(f, at)` | Moves `f` to the place `at`. It gives 0, or another value if it cannot. |
| `native_read_some(f, at, to, len)` | Reads at most `len` bytes at the place `at` of `f`, and gives the count it read. |
| `native_read_at(f, at, to, len)` | Reads `len` bytes at the place `at` of `f`. It gives false if the file ends first. |
