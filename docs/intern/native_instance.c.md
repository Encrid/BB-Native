# src/native_instance.c

This file makes and frees a module instance.
An instance carries the entry table, the two memory bases, and the functions found in it.

## The size of the header

`native_knows_header` first checks that the private memory holds 148 bytes. It then reads `size` from the private memory, and writes the line of `docs/extern/bridge_native_api.h.md`, *The size of the header*, for another size.
It refuses an instance with no private memory with the other line there, since each accessor would read the header through a null `private_base`.

## Functions

| Function | Result |
| --- | --- |
| `native_holds_header` | Gives whether the private memory of `len` bytes holds a header of `size` bytes, and writes the error if not. |
| `native_knows_header` | Gives whether the private memory holds a header whose size this backend knows, 148 or 152 bytes, and writes the error if not. |
| `native_take_memory` | Points the table at a memory `shared` or `private` of `bridge`, and gives true. It skips a memory of another field. It refuses that name in another namespace, or a second one. |
| `instance_create` | Takes an instance from `native_allocate`, fills its table, and points it at the shared and private memory. It refuses a memory of another namespace or a second one, a header of another size, and an instance with no private memory. |
| `instance_destroy` | Frees the functions found in the instance, then the instance. |
| `instance_copy` | Copies the flag `started` of the table of `from` into `to`, and gives 0. Thus a worker passes `BRIDGE_NATIVE_CHECK_START` as the instance of its module does. The globals are already shared: `docs/intern/native_backend.c.md`. |
