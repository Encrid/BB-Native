/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The cut of the beside rule: src/native_beside.c built with NATIVE_CUT_EVERY,
** under another name, so it gives every library beside a module.
*/
#define BRIDGE_NATIVE_TEST_BUILD 1
#define NATIVE_CUT_EVERY 1
#define native_give_beside beside_cut_give_beside

#include "../../src/native_beside.c"
