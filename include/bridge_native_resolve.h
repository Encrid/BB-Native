/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_RESOLVE_H
    #define BRIDGE_NATIVE_RESOLVE_H

    #include <assert.h>

    #include "bridge_native_cell.h"

static inline uint32_t bridge_native_resolve_kept(const bridge_api_t *api,
    const bridge_native_cell_t *c, uint32_t kind, uint32_t stride)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint32_t base = bridge_native_get_own(api, h->kept, c->slot);
    uint32_t a = (uint32_t)(c->ab >> 32);
    uint32_t cell;

    if (kind == BRIDGE_SINGLETON) {
        assert(base != 0);
        return (base + c->field);
    }
    assert(a < h->entities);
    if (kind == BRIDGE_SPARSE_SET) {
        cell = bridge_native_get_shared(api, base, a);
        assert(cell != 0);
        return (cell + c->field);
    }
    assert(kind == BRIDGE_DIRECT_INDEXED);
    assert(bridge_native_is_present(api, base, a));
    return (base + a * stride + c->field);
}

static inline void *bridge_native_resolve(const bridge_api_t *api,
    const bridge_native_cell_t *c)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint32_t table = (uint32_t)(c->ab >> 32);
    uint32_t row = (uint32_t)c->ab;
    uint32_t stride;
    uint32_t kind;
    uint32_t base;

    assert(c->slot < h->types);
    stride = bridge_native_get_own(api, h->stride, c->slot);
    assert(!c->store || bridge_native_get_own(api, h->write, c->slot));
    assert(c->field + c->width <= stride);
    kind = bridge_native_get_own(api, h->kind, c->slot);
    if (kind != BRIDGE_TABLE && kind != BRIDGE_TOGGLE)
        return (api->shared_base
            + bridge_native_resolve_kept(api, c, kind, stride));
    base = bridge_native_get_column(api, c->slot, table);
    assert(row < bridge_native_get_table_rows(api, table));
    return (api->shared_base + base + row * stride + c->field);
}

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

    assert(row < bridge_native_get_table_rows(api, table));
    block = (const uint64_t *)(api->shared_base
        + bridge_native_get_shared(api, h->blocks, table));
    return (block[row]);
}

#endif
