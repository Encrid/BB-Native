/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_REACH_H
    #define BRIDGE_NATIVE_REACH_H

    #include "bridge_native_locate.h"
    #include "bridge_native_resolve.h"

static inline bool bridge_native_has(const bridge_api_t *api, uint32_t slot,
    uint64_t id)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint32_t kind;
    uint32_t base;

    if (slot >= h->types)
        return (false);
    kind = bridge_native_get_own(api, h->kind, slot);
    base = bridge_native_get_own(api, h->kept, slot);
    if (kind == BRIDGE_SINGLETON)
        return (base != 0);
    if (!bridge_native_is_live(api, id))
        return (false);
    if (kind == BRIDGE_TABLE || kind == BRIDGE_TOGGLE)
        return (bridge_native_find_value(api, id, slot) != 0);
    if (kind == BRIDGE_SPARSE_SET)
        return (bridge_native_get_shared(api, base, (uint32_t)id) != 0);
    return (bridge_native_is_present(api, base, (uint32_t)id));
}

static inline uint64_t *bridge_native_get_toggle_word(const bridge_api_t *api,
    const bridge_native_cell_t *c)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint32_t table = (uint32_t)(c->ab >> 32);
    uint32_t row = (uint32_t)c->ab;
    uint32_t check = bridge_native_check_cell(api, c);
    uint32_t base;

    if (!check && bridge_native_get_own(api, h->kind, c->slot)
        != BRIDGE_TOGGLE)
        check = BRIDGE_NATIVE_CHECK_TOGGLE;
    if (check)
        bridge_native_fail(api, check);
    base = bridge_native_get_column(api, c->slot, table);
    if (row >= bridge_native_get_table_rows(api, table))
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_ROW);
    return (bridge_native_get_bits(api, base) + (row >> 6));
}

static inline bool bridge_native_is_on(const bridge_api_t *api, uint32_t slot,
    uint32_t table, uint32_t row)
{
    const bridge_native_cell_t c = { BRIDGE_NATIVE_AT(table, row), slot, 0, 0,
        false };

    return ((*bridge_native_get_toggle_word(api, &c) >> (row & 63u)) & 1u);
}

static inline void bridge_native_set_toggle(const bridge_api_t *api,
    const bridge_native_cell_t *c, bool on)
{
    uint64_t *word = bridge_native_get_toggle_word(api, c);
    uint64_t bit = (uint64_t)1 << ((uint32_t)c->ab & 63u);

    if (on)
        *word |= bit;
    else
        *word &= ~bit;
}

static inline const bridge_trigger_t *bridge_native_get_trigger(
    const bridge_api_t *api, uint32_t observer, uint32_t i)
{
    const bridge_list_t *list = bridge_native_get_list(api, observer);

    if (i >= list->count)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_TRIGGER);
    return ((const bridge_trigger_t *)(api->private_base + list->at) + i);
}

#endif
