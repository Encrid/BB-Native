# src/native_send.c

This file gives the entry `send`. Like `resize`, it hands its arguments to `native_enter`: `docs/intern/native_resize.c.md`.

## Functions

| Function | Result |
| --- | --- |
| `native_send` | Reaches the module's `send` entry with the slot and the offset, and fails `BRIDGE_NATIVE_CHECK_SEND` when Bridge did not set it. |
