/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_COLUMN_H
    #define BRIDGE_NATIVE_COLUMN_H

    #include "bridge_native_resolve.h"

typedef struct {
    uint32_t slot;
    uint32_t table;
    uint32_t first;
    uint32_t count;
    uint32_t field;
    uint32_t width;
} bridge_native_column_t;

static inline uint8_t *bridge_native_column(const bridge_api_t *api,
    const bridge_native_column_t *s, bool store, uint32_t *stride)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint32_t check = bridge_native_check_cell(api, &(bridge_native_cell_t){
        0, s->slot, s->field, s->width, store });
    uint32_t kind;
    uint32_t base;

    if (check)
        bridge_native_fail(api, check);
    *stride = bridge_native_get_own(api, h->stride, s->slot);
    kind = bridge_native_get_own(api, h->kind, s->slot);
    if (kind != BRIDGE_TABLE && kind != BRIDGE_TOGGLE)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_COLUMN);
    base = bridge_native_get_column(api, s->slot, s->table);
    if (s->first + (uint64_t)s->count
        > bridge_native_get_table_rows(api, s->table))
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_ROW);
    return (api->shared_base + base + (uint64_t)s->first * *stride
        + s->field);
}

static inline void bridge_native_column_get(const bridge_api_t *api,
    const bridge_native_column_t *s, void *to)
{
    uint32_t stride;
    const uint8_t *from = bridge_native_column(api, s, false, &stride);
    uint8_t *out = to;
    uint32_t i = 0;

    if (!s->count)
        return;
    if (stride == s->width) {
        memmove(out, from, (size_t)s->count * s->width);
        return;
    }
    while (i < s->count) {
        memmove(out + (size_t)i * s->width, from + (size_t)i * stride,
            s->width);
        i++;
    }
}

static inline void bridge_native_column_set(const bridge_api_t *api,
    const bridge_native_column_t *s, const void *from)
{
    uint32_t stride;
    uint8_t *to = bridge_native_column(api, s, true, &stride);
    const uint8_t *in = from;
    uint32_t i = 0;

    if (!s->count)
        return;
    if (stride == s->width) {
        memmove(to, in, (size_t)s->count * s->width);
        return;
    }
    while (i < s->count) {
        memmove(to + (size_t)i * stride, in + (size_t)i * s->width,
            s->width);
        i++;
    }
}

#endif
