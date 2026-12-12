# include/bridge_native_message.h

This header sends a message, and reads the messages that an observer hears: https://github.com/Encrid/Bridge/blob/feat/data/docs/extern/bridge_abi.h.md#send.
BB-Wasm gives the same macros. Thus a module sends and hears with the same code on each backend.

## A send

A message is a value of a type that the module declared with `BRIDGE_MESSAGE`. No entity carries it.
`bridge_native_send(api, slot, value)` lends `value` to the scratch arena, and calls the entry `send`.
It checks the size of the value as `bridge_native_attach` does: `docs/extern/bridge_native_value.h.md`.
The barrier after the call hands the value to each observer of the type. A tag takes only `BRIDGE_ZEROED`: `BRIDGE_SEND_ZEROED` in `docs/extern/bridge_module.h.md`.

## The messages of an observer

An observer of `BRIDGE_ON_MESSAGE` has values in place of triggers, in the order of the sends. Its list in the private memory gives their count.
`bridge_native_get_message(api, observer, i, size)` gives the address of value `i`, `size` bytes after value `i - 1`.
An `i` of the count or more fails `BRIDGE_NATIVE_CHECK_MESSAGE`.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_send` | Sends a value of a message type. |
| `bridge_native_get_message` | Gives the address of a value that an observer hears. |
