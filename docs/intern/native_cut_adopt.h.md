# src/native_cut_adopt.h

This private header holds the cut `NATIVE_CUT_ADOPT` of the tests. Only `src/native_backend.c` includes it.
The define `NATIVE_CUT_ADOPT` makes the constant `NATIVE_ANY_BLOCK` true, for the false of a row. Else it is false.
The guard of each cut: `docs/intern/native_cut_length.h.md`.
