# src/native_key.c

This file deletes the thread key of a module before `module_destroy` closes its library.
On macOS, a module of `BRIDGE_MODULE` keeps the table of each thread in a thread key, and exports the key as `bridge_native_key`: `docs/extern/bridge_native_self.h.md`.
A key that no one deletes stays taken until the process ends, and a process has a limited count of keys. Thus each reload would take one more key.

## Functions

| Function | Result |
| --- | --- |
| `native_drop_key(lib)` | On macOS, finds `bridge_native_key` in the library, and deletes the key if the module made it. A module without `BRIDGE_MODULE` has no such export. On the other systems, it does nothing. |
