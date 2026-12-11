# src/native_ask.c

This file gives the three entries that ask Bridge: `describe` and `find` about the types, and `queued` about the queue of the module.
Each takes offsets into the scratch arena and reaches `native_enter`: `docs/intern/native_inside.h.md`, *The invariant*.

## Functions

| Function | Result |
| --- | --- |
| `native_describe` | Reaches the module's `describe` entry with the offset. |
| `native_find` | Reaches the module's `find` entry with the offset, and fails `BRIDGE_NATIVE_CHECK_FIND` when Bridge did not set it. |
| `native_queued` | Reaches the module's `queued` entry with the room, and fails `BRIDGE_NATIVE_CHECK_QUEUED` when Bridge did not set it. |
