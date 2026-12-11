# src/native_ask.c

This file gives the two entries that ask Bridge about the types: `describe` and `find`.
Each takes an offset into the scratch arena and reaches `native_enter`: `docs/intern/native_inside.h.md`, *The invariant*.

## Functions

| Function | Result |
| --- | --- |
| `native_describe` | Reaches the module's `describe` entry with the offset. |
| `native_find` | Reaches the module's `find` entry with the offset, and fails `BRIDGE_NATIVE_CHECK_FIND` when Bridge did not set it. |
