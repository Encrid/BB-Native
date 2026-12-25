/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_RESOLVE_H
    #define BRIDGE_NATIVE_RESOLVE_H

    #include "bridge_native_cell.h"

static inline uint32_t bridge_native_resolve_kept(const bridge_api_t *api,
    const bridge_native_cell_t *c, uint32_t kind, uint32_t stride)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint32_t base = bridge_native_get_own(api, h->kept, c->slot);
    uint32_t index = (uint32_t)c->ab;
    uint32_t cell = 0;

    if (kind == BRIDGE_SINGLETON)
        return (base ? base + c->field : 0);
    if (!c->ab || !bridge_native_is_alive(api, c->ab))
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_ID);
    if (kind == BRIDGE_SPARSE_SET)
        cell = bridge_native_get_shared(api, base, index);
    else if (base && bridge_native_is_present(api, base, index))
        cell = base + index * stride;
    return (cell ? cell + c->field : 0);
}

static inline uint32_t bridge_native_resolve_row(const bridge_api_t *api,
    const bridge_native_cell_t *c, uint32_t stride)
{
    uint32_t table = (uint32_t)(c->ab >> 32);
    uint32_t row = (uint32_t)c->ab;
    uint32_t base = bridge_native_get_column(api, c->slot, table);

    if (row >= bridge_native_get_table_rows(api, table))
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_ROW);
    return (base + row * stride + c->field);
}

static inline uint32_t bridge_native_check_cell(const bridge_api_t *api,
    const bridge_native_cell_t *c)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint32_t check = 0;

    if (c->slot >= h->types)
        return (BRIDGE_NATIVE_CHECK_SLOT);
    if (h->access && api->private_base[h->access + c->slot]
        < (c->store ? BRIDGE_WRITE : BRIDGE_READ))
        check = BRIDGE_NATIVE_CHECK_ACCESS;
    else if (c->store && !bridge_native_get_own(api, h->write, c->slot))
        check = BRIDGE_NATIVE_CHECK_WRITE;
    else if (c->field + (uint64_t)c->width
        > bridge_native_get_own(api, h->stride, c->slot))
        check = BRIDGE_NATIVE_CHECK_FIELD;
    return (check);
}

[[gnu::always_inline]] static inline void *bridge_native_resolve(
    const bridge_api_t *api, const bridge_native_cell_t *c)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint32_t check = bridge_native_check_cell(api, c);
    uint32_t stride;
    uint32_t kind;
    uint32_t at;

    if (check)
        bridge_native_fail(api, check);
    stride = bridge_native_get_own(api, h->stride, c->slot);
    kind = bridge_native_get_own(api, h->kind, c->slot);
    if (kind == BRIDGE_TABLE || kind == BRIDGE_TOGGLE)
        at = bridge_native_resolve_row(api, c, stride);
    else
        at = bridge_native_resolve_kept(api, c, kind, stride);
    if (!at)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_KEPT);
    return (api->shared_base + at);
}

#endif
