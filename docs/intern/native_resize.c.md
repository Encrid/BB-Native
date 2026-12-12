# src/native_resize.c

This file gives the entry `resize`. It takes an offset into the scratch arena and reaches `native_enter`: `docs/intern/native_inside.h.md`, *The invariant*.

## Functions

| Function | Result |
| --- | --- |
| `native_resize` | Reaches the module's `resize` entry with the offset, and fails `BRIDGE_NATIVE_CHECK_RESIZE` when Bridge did not set it. |
