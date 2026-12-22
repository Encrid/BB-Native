# src/native_header.c

This file checks the header and the memories that `instance_create` of `src/native_instance.c` gives an instance.
Both backends refuse a bad input with the same text, in the same order.
The header comes first. Then each memory in turn is checked for null, for its namespace, and for a second one.

## The header

`native_knows_header` gets the memory `private`, or null when the instance has none.
A null private memory is refused first, with the text of a null memory.
It checks that the private memory holds 148 bytes, and 152 for a header of 152 bytes. It reads `size` from it, and writes the line of `docs/extern/bridge_native_api.h.md`, *The size of the header*, for another size.
It refuses an instance with no private memory with the other line there, since each accessor would read the header through a null `private_base`.

The define `NATIVE_CUT_LENGTH` makes the constant `NATIVE_LONGER` of `src/native_inside.h` true, else it is false.
The test build `bridge_native_longer` sets it, and the test program loads that build for the mode `rules-header-longer`. Then the check reads each private memory as a long one, and the case of the generated headers must fail.

The define `NATIVE_CUT_HEADER_SIZE` makes the constant `NATIVE_ANY_HEADER` true, else it is false.
With it, the check takes a header of any size that the private memory holds.
The test build `bridge_native_blind` sets it, for the false of the twin rows on the size of the header.

## The memories

`native_take_memory` points the table at a memory `shared` or `private` of `bridge`. It skips a memory of another field.
`refuse_memory` writes the text of each of these 3 faults of a memory.

## Functions

| Function | Result |
| --- | --- |
| `refuse_header` | Writes the error for no private memory, a short private memory, or a header of another size, and gives false. |
| `refuse_memory` | Writes the error for a null memory, a memory of another namespace, or a second one, and gives false. |
| `native_knows_header` | Gives whether the private memory holds a header whose size this backend knows, 148 or 152 bytes, and writes the error if not. |
| `native_take_memory` | Points the table at a memory `shared` or `private` of `bridge`, and gives true. Else it gives what `refuse_memory` gives. |
