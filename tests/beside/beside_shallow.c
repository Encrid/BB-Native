/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The second cut of the beside rule: src/native_beside.c built with
** NATIVE_CUT_SHALLOW, under another name, so it gives the libraries that the
** module imports and follows no import of a library.
*/
#define BRIDGE_NATIVE_TEST_BUILD 1
#define NATIVE_CUT_SHALLOW 1
#define native_give_beside beside_shallow_give_beside

#include "../../src/native_beside.c"
