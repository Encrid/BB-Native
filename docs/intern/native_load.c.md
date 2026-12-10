# src/native_load.c

This file fills the entry table a module reads, and gives four of its entries.
`declare`, `add_system`, `observe` and `describe` each take an offset into the scratch arena and reach `native_enter`.
`docs/intern/native_inside.h.md`, *The invariant*, describes `native_enter`.

## Functions

| Function | Result |
| --- | --- |
| `declare` | Reaches the module's `declare` entry with the offset it was given. |
| `add_system` | Reaches the module's `add_system` entry with the offset. |
| `observe` | Reaches the module's `observe` entry with the offset. |
| `describe` | Reaches the module's `describe` entry with the offset. |
| `native_fill_api` | Writes the ten entry pointers into `bridge_api_t`: the nine of Bridge and `fail`. |
