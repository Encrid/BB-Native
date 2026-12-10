/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_LOCATE_H
    #define BRIDGE_NATIVE_LOCATE_H

    #include "bridge_native_cell.h"

static inline uint64_t bridge_native_get_location(const bridge_api_t *api,
    uint64_t id)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    const bridge_entity_t *e;

    if ((uint32_t)id >= h->entities)
        return (UINT64_MAX);
    e = (const bridge_entity_t *)(api->shared_base + h->entity_index)
        + (uint32_t)id;
    if (e->generation != (uint32_t)(id >> 32))
        return (UINT64_MAX);
    return (((uint64_t)e->table << 32) | e->row);
}

static inline bool bridge_native_is_live(const bridge_api_t *api, uint64_t id)
{
    return (id != 0 && bridge_native_get_location(api, id) != UINT64_MAX);
}

static inline uint64_t bridge_native_get_entity(const bridge_api_t *api,
    uint32_t table, uint32_t row)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    const uint64_t *block;

    if (row >= bridge_native_get_table_rows(api, table))
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_ROW);
    block = (const uint64_t *)(api->shared_base
        + bridge_native_get_shared(api, h->blocks, table));
    return (block[row]);
}

#endif
