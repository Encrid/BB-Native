/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_SORT_KEY_H
    #define BRIDGE_NATIVE_SORT_KEY_H

    #include <string.h>

    #include "bridge_native.h"
    #include "bridge_native_resolve.h"

    #define BRIDGE_SORT_KIND(v) _Generic((v), \
        float: BRIDGE_SORT_FLOAT, double: BRIDGE_SORT_FLOAT, \
        char: BRIDGE_SORT_SIGNED, signed char: BRIDGE_SORT_SIGNED, \
        short: BRIDGE_SORT_SIGNED, int: BRIDGE_SORT_SIGNED, \
        long: BRIDGE_SORT_SIGNED, long long: BRIDGE_SORT_SIGNED, \
        bool: BRIDGE_SORT_UNSIGNED, unsigned char: BRIDGE_SORT_UNSIGNED, \
        unsigned short: BRIDGE_SORT_UNSIGNED, unsigned: BRIDGE_SORT_UNSIGNED, \
        unsigned long: BRIDGE_SORT_UNSIGNED, \
        unsigned long long: BRIDGE_SORT_UNSIGNED)

static constexpr uint32_t BRIDGE_SORT_RECORD = 16;

typedef struct {
    uint32_t at;
    uint32_t count;
} bridge_sorted_t;

typedef struct {
    uint32_t slot;
    uint32_t field;
    uint32_t width;
    uint32_t kind;
} bridge_sort_key_t;

typedef int32_t (*bridge_compare_t)(uint64_t a, uint64_t b);

enum bridge_sort_kind : uint32_t {
    BRIDGE_SORT_UNSIGNED,
    BRIDGE_SORT_SIGNED,
    BRIDGE_SORT_FLOAT
};

static inline uint64_t bridge_order_key(uint64_t v, uint32_t width,
    uint32_t kind)
{
    uint32_t shift = 64u - width * 8u;

    if (kind == BRIDGE_SORT_FLOAT && width == 4)
        return (v >> 31 ? ~v & 0xffffffffu : v | 0x80000000u);
    if (kind == BRIDGE_SORT_FLOAT)
        return (v >> 63 ? ~v : v | (uint64_t)1 << 63);
    if (kind == BRIDGE_SORT_SIGNED)
        return ((uint64_t)((int64_t)(v << shift) >> shift)
            ^ (uint64_t)1 << 63);
    return (v);
}

static inline uint64_t bridge_native_read_key(const bridge_api_t *api,
    const bridge_sort_key_t *k, uint32_t table, uint32_t row)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint64_t ab = ((uint64_t)table << 32) | row;
    uint64_t v = 0;
    uint32_t kind;

    if (k->slot >= h->types)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_SLOT);
    kind = bridge_native_get_own(api, h->kind, k->slot);
    if (kind != BRIDGE_TABLE && kind != BRIDGE_TOGGLE)
        ab = bridge_native_get_entity(api, table, row);
    memcpy(&v, bridge_native_resolve(api, &(bridge_native_cell_t){ ab,
        k->slot, k->field, k->width, false }), k->width);
    return (bridge_order_key(v, k->width, k->kind));
}

static inline uint64_t *bridge_native_put_rows(const bridge_api_t *api,
    const bridge_sort_key_t *k, uint32_t table, uint64_t *r)
{
    uint32_t rows = bridge_native_get_table_rows(api, table);
    uint32_t row = 0;

    while (row < rows) {
        r[0] = k ? bridge_native_read_key(api, k, table, row) : 0;
        r[1] = bridge_native_get_entity(api, table, row);
        r += 2;
        row++;
    }
    return (r);
}

static inline bridge_sorted_t bridge_native_collect(const bridge_api_t *api,
    uint32_t query, const bridge_sort_key_t *k)
{
    const bridge_query_t *q = bridge_native_get_query(api, query);
    uint32_t count = 0;
    uint32_t at;
    uint64_t *r;
    uint32_t i = 0;

    while (i < q->spans)
        count += bridge_native_get_table_rows(api,
            *bridge_native_get_span(api, q, i++));
    at = bridge_native_take(api, count * BRIDGE_SORT_RECORD);
    if (!at)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_SORT);
    r = (uint64_t *)(api->private_base + at);
    i = 0;
    while (i < q->spans)
        r = bridge_native_put_rows(api, k, *bridge_native_get_span(api, q,
            i++), r);
    return ((bridge_sorted_t){ at, count });
}

#endif
