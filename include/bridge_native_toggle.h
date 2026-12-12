/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_TOGGLE_H
    #define BRIDGE_NATIVE_TOGGLE_H

    #include "bridge_native_resolve.h"

static inline uint32_t bridge_native_get_toggle_column(const bridge_api_t *api,
    const bridge_native_cell_t *c)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint32_t check = bridge_native_check_cell(api, c);

    if (!check && bridge_native_get_own(api, h->kind, c->slot)
        != BRIDGE_TOGGLE)
        check = BRIDGE_NATIVE_CHECK_TOGGLE;
    if (check)
        bridge_native_fail(api, check);
    return (bridge_native_get_column(api, c->slot, (uint32_t)(c->ab >> 32)));
}

static inline uint64_t *bridge_native_get_toggle_word(const bridge_api_t *api,
    const bridge_native_cell_t *c, uint32_t *column)
{
    uint32_t table = (uint32_t)(c->ab >> 32);
    uint32_t row = (uint32_t)c->ab;

    *column = bridge_native_get_toggle_column(api, c);
    if (row >= bridge_native_get_table_rows(api, table))
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_ROW);
    return (bridge_native_get_bits(api, *column) + (row >> 6));
}

static inline bool bridge_native_is_on(const bridge_api_t *api, uint32_t slot,
    uint32_t table, uint32_t row)
{
    const bridge_native_cell_t c = { BRIDGE_NATIVE_AT(table, row), slot, 0, 0,
        false };
    uint32_t column;

    return ((*bridge_native_get_toggle_word(api, &c, &column) >> (row & 63u))
        & 1u);
}

static inline void bridge_native_set_toggle(const bridge_api_t *api,
    const bridge_native_cell_t *c, bool on)
{
    uint32_t column;
    uint64_t *word = bridge_native_get_toggle_word(api, c, &column);
    uint64_t bit = (uint64_t)1 << ((uint32_t)c->ab & 63u);
    bool was = (*word & bit) != 0;
    uint32_t *count = (uint32_t *)(api->shared_base + column - 12u);

    if (was == on)
        return;
    *word ^= bit;
    *count += on ? 1u : UINT32_MAX;
}

static inline uint32_t bridge_native_next_on(const bridge_api_t *api,
    uint32_t slot, uint32_t table, uint32_t row)
{
    const bridge_native_cell_t c = { BRIDGE_NATIVE_AT(table, 0), slot, 0, 0,
        false };
    uint32_t base = bridge_native_get_toggle_column(api, &c);
    uint32_t rows = bridge_native_get_table_rows(api, table);
    uint32_t count;
    const uint64_t *bits;

    if (row >= rows)
        return (rows);
    count = bridge_native_get_shared(api, base - 12u, 0);
    if (count == 0)
        return (rows);
    if (count == rows)
        return (row);
    bits = bridge_native_get_bits(api, base);
    while (row < rows && !(bits[row >> 6] >> (row & 63u)))
        row = (row | 63u) + 1u;
    if (row < rows)
        row += (uint32_t)__builtin_ctzll(bits[row >> 6] >> (row & 63u));
    return (row < rows ? row : rows);
}

#endif
