# include/bridge_native_refs.h

This header asks Bridge about the references between entities, and clones entities with their references.
BB-Wasm gives the same calls. Thus a module asks with the same code on each backend.

## The holders of a target

`bridge_native_copy_holders(api, ask)` copies the holders of a target into `ask->to`, through the entry `holders`.
A holder names `ask->target` in a field of clear or cascade of the type `ask->slot`.
`bridge_holders_ask_t` holds `slot`, `target`, `to` and `room`, the bytes of `to`.
The ids and a `bridge_holders_t` borrow the scratch arena during the call, as for `queued`. When it lacks the room, the call fails `BRIDGE_NATIVE_CHECK_SCRATCH_HOLDERS`.

It gives how many holders there are, and copies their ids, 8 bytes each, only when they fit in `room`. `BRIDGE_HOLDERS(ask)` calls it.
A Bridge without the entry leaves `holders` unset. A call then fails `BRIDGE_NATIVE_CHECK_HOLDERS`, as for `find`.

## A clone

`bridge_native_clone(api, from, to, count)` asks Bridge for a copy of each of the `count` entities of `from`, through the entry `clone`. It writes the new ids into `to`, in the order of `from`.
The sources, the new ids and a `bridge_clone_t` borrow the scratch arena during the call. When it lacks the room, the call fails `BRIDGE_NATIVE_CHECK_SCRATCH_CLONE`.

It gives how many new ids Bridge wrote: `count`, or 0 when Bridge refuses the call. The barrier after the call makes the copies.
`BRIDGE_CLONE(from, to, count)` calls it. A Bridge without the entry leaves `clone` unset. A call then fails `BRIDGE_NATIVE_CHECK_CLONE`.

## Functions

| Function | Result |
| --- | --- |
| `bridge_native_copy_holders` | Copies the holders of a target, and gives their count. |
| `bridge_native_clone` | Clones a list of entities, and gives the count of new ids. |
