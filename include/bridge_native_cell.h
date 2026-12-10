/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_CELL_H
    #define BRIDGE_NATIVE_CELL_H

    #include "bridge_native_kept.h"
    #include "bridge_native_value.h"

    #define BRIDGE_NATIVE_AT(a, b) \
        (((uint64_t)(uint32_t)(a) << 32) | (uint32_t)(b))

typedef struct {
    uint64_t ab;
    uint32_t slot;
    uint32_t field;
    uint32_t width;
    bool store;
} bridge_native_cell_t;

static inline uint32_t bridge_native_get_own(const bridge_api_t *api,
    uint32_t list, uint32_t i)
{
    return (((const uint32_t *)(api->private_base + list))[i]);
}

static inline uint32_t bridge_native_get_shared(const bridge_api_t *api,
    uint32_t list, uint32_t i)
{
    return (((const uint32_t *)(api->shared_base + list))[i]);
}

static inline uint32_t bridge_native_get_table_rows(const bridge_api_t *api,
    uint32_t table)
{
    const bridge_header_t *h = bridge_native_get_header(api);

    if (table >= h->tables)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_TABLE);
    return (bridge_native_get_shared(api, h->rows, table));
}

static inline bool bridge_native_is_present(const bridge_api_t *api,
    uint32_t base, uint32_t index)
{
    const uint64_t *bits = bridge_native_get_bits(api, base);

    return ((bits[index >> 6] >> (index & 63u)) & 1u);
}

static inline uint32_t bridge_native_get_column(const bridge_api_t *api,
    uint32_t slot, uint32_t table)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint32_t base;

    if (table >= h->tables)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_TABLE);
    base = bridge_native_get_own(api, h->column_base, table * h->types + slot);
    if (!base)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_COLUMN);
    return (base);
}

#endif
