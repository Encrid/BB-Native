# src/native_check.c

This file gives the entry `fail` of the table, ends a call at a refused entry, and tells `call` which check failed.
`docs/extern/bridge_native_api.h.md`, *A failed check*, tells what a module sees.

## A failed check

`native_fail` keeps the first check that fails during a call, with an atomic compare and swap. A number that names no check becomes `BRIDGE_NATIVE_CHECKS`.
On the thread of the call, it jumps back into `call`. On another thread, it ends that thread, so it never returns.

`native_tell_failed` runs when the function of `call` is over. It takes the failed check, and gives back the check of a call around it.
With a check, it writes `the module failed a check: %s`, with the name from `NATIVE_CHECK_NAMES`, and gives -1.
`NATIVE_CHECK_NAMES` takes the texts of `BRIDGE_CHECK_TEXTS` of `include/bridge_check.h`, in the order of the codes. A `static_assert` refuses a build where their count is not `BRIDGE_NATIVE_CHECKS`.

## Functions

| Function | Result |
| --- | --- |
| `native_fail` | Keeps a failed check, then jumps back into `call` or ends the thread. Never returns. |
| `native_refuse` | Marks the call as refused, and jumps back into `call`: `docs/intern/native_inside.h.md`, *The invariant*. |
| `native_tell_failed` | Gives 0 when no check failed. Else writes the name of the check and gives -1. |
