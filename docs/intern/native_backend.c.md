# src/native_backend.c

This file starts and stops the backend, states what it guarantees, and adopts a block of memory.
The backend has 1 setting, `copies`, the folder of the copies of the modules: `docs/intern/native_copies.c.md`.

## What the backend guarantees

`backend_get_capabilities` answers `BACKEND_RELOAD | BACKEND_SIDE_BY_SIDE | BACKEND_UNLOAD | BACKEND_COPY`.
It keeps no work limit, no timeout, no cap on memory and no cap on elements, because a module runs as code in this process.

Each image opens a copy of its own at a new path: `docs/intern/native_copy.c.md`.
Thus two images of one module are two libraries, each with its own globals: `readme.md`, *The copies*.
The instances of one image share the globals of its library. `instance_copy` thus copies only the flag `started` of the table: `docs/intern/native_instance.c.md`.

## What the library exports

The library compiles its sources with `-fvisibility=hidden`, and links `os.a` of mosl v0.9.1, which hides each function of the layer.
So the library exports only the 20 functions that `BACKEND_EXPORT` marks. `tests/exports/exports.toml` lists them.
The cases of `tests/cases/exports.toml` read the exports of the built library on each target, and claim that they equal the list.
No other binary can bind to a function inside the library: `https://github.com/Encrid/Bridge/blob/v0.18.1/docs/decisions/one_mosl.md`.

## Functions

| Function | Result |
| --- | --- |
| `backend_create` | Gives a new backend from `native_allocate`, with the folder of `native_copies_take`. If that refuses, it destroys the backend, and gives null with the reason in `err`. |
| `backend_destroy` | Frees the folder of the copies and the backend. |
| `backend_get_capabilities` | Gives the flags the backend keeps: reload, side by side, unload and copy. |
| `memory_get_shape` | Asks for no reservation, no guard and no granule. |
| `memory_adopt` | Gives a handle that holds the place and the length of the block that Bridge reserved. The block is already addressable. It refuses a null pointer, since `instance_create` reads the header from it. With no memory for the handle, it gives null. |
