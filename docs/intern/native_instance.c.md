# src/native_instance.c

This file makes and frees a module instance.
An instance carries the entry table, the two memory bases, and the functions found in it.

## The size of the header

`native_knows_header` reads `size` from the private memory, and writes the line of `docs/extern/bridge_native_api.h.md`, *The size of the header*, for another size.
An instance with no private memory has no header, and `native_knows_header` lets it be.

## Functions

| Function | Result |
| --- | --- |
| `native_knows_header` | Gives whether the header has the size that this backend knows, and writes the error if not. |
| `instance_create` | Takes an instance from `native_allocate`, fills its table, and points it at the shared and private memory. It refuses a header of another size. |
| `instance_destroy` | Frees the functions found in the instance, then the instance. |
