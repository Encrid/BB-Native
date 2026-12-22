/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"

BRIDGE_MODULE;

constexpr uint32_t SLICE_ROWS = 10;

BRIDGE_FUNC(init)
{
    return (0);
}

/*
** Gives the count of rows that the slice of the call walks, of a table of
** SLICE_ROWS rows. The variants build the module with a cut of
** include/bridge_native_slice.h: nslice_rows_old with
** BRIDGE_NATIVE_TEST_CUT_EMPTY, nslice_rows_blind with
** BRIDGE_NATIVE_TEST_CUT_SIZE, and nslice_rows_unbound with
** BRIDGE_NATIVE_TEST_CUT_BOUND. Each also sets BRIDGE_NATIVE_TEST_BUILD.
*/
BRIDGE_FUNC(rows)
{
    uint32_t first = BRIDGE_SLICE_FIRST(SLICE_ROWS);
    uint32_t end = BRIDGE_SLICE_END(SLICE_ROWS);

    return ((int)(end - first));
}
