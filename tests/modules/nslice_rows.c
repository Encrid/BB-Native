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
** Reads the slice at BRIDGE_SLICE_AT for each size of the header, as a reader
** that does not check the size: slice 0 of 0 for a count of 0.
*/
static uint32_t blind_rows(void)
{
    bridge_slice_t s;

    memcpy(&s, BRIDGE_NATIVE_SELF->private_base + BRIDGE_SLICE_AT, sizeof(s));
    if (!s.slices || s.slice >= s.slices)
        return (0);
    return (SLICE_ROWS * (s.slice + 1u) / s.slices
        - SLICE_ROWS * s.slice / s.slices);
}

/*
** Gives the count of rows that the slice of the call walks, of a table of
** SLICE_ROWS rows. OLD reads a slice of a count of 0 as slice 0 of 1, as the
** earlier fallback did: then the call walks all the rows. BLIND reads the
** slice with no check of the size of the header.
*/
BRIDGE_FUNC(rows)
{
    uint32_t first = BRIDGE_SLICE_FIRST(SLICE_ROWS);
    uint32_t end = BRIDGE_SLICE_END(SLICE_ROWS);

    if (BLIND)
        return ((int)blind_rows());
    if (OLD && !bridge_native_get_slice(BRIDGE_NATIVE_SELF).slices)
        end = SLICE_ROWS;
    return ((int)(end - first));
}
