/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_LIST_H
    #define BRIDGE_NATIVE_LIST_H

    #include "bridge_native_locate.h"
    #include "bridge_native_resolve.h"

typedef struct {
    uint32_t items;
    uint32_t count;
    uint32_t room;
    uint32_t item;
} bridge_native_place_t;

static inline uint32_t bridge_native_find_list(const bridge_api_t *api,
    uint32_t slot, uint32_t field)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint32_t record = bridge_native_get_own(api, h->lists, slot);
    uint32_t count = record ? bridge_native_get_shared(api, record, 0) : 0;
    uint32_t k = 0;

    while (k < count
        && bridge_native_get_shared(api, record, 2u + 4u * k) != field)
        k++;
    if (k == count)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_NO_LIST);
    return (k);
}

static inline uint32_t bridge_native_list_index(const bridge_api_t *api,
    const bridge_native_cell_t *c)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint32_t kind = bridge_native_get_own(api, h->kind, c->slot);

    if ((kind | 2u) == BRIDGE_TOGGLE)
        return ((uint32_t)bridge_native_get_entity(api,
            (uint32_t)(c->ab >> 32), (uint32_t)c->ab));
    return (kind == BRIDGE_SINGLETON ? 0 : (uint32_t)c->ab);
}

static inline bridge_native_place_t bridge_native_place_list(
    const bridge_api_t *api, const bridge_native_cell_t *c)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint32_t head = (uint32_t)((uint8_t *)bridge_native_resolve(api, c)
        - api->shared_base);
    uint32_t k = bridge_native_find_list(api, c->slot, c->field);
    uint32_t record = bridge_native_get_own(api, h->lists, c->slot);
    uint32_t cell = bridge_native_get_shared(api, record, 1) + 8u
        * (bridge_native_list_index(api, c)
        * bridge_native_get_shared(api, record, 0) + k);
    bridge_native_place_t l = { bridge_native_get_shared(api, cell, 0),
        bridge_native_get_shared(api, head, 1),
        bridge_native_get_shared(api, cell, 1),
        bridge_native_get_shared(api, record, 3u + 4u * k) };

    l.count = l.count < l.room ? l.count : l.room;
    if (!l.items)
        l.items = head + 8u;
    else if ((uint32_t)(l.items - h->heap_lo) + (uint64_t)l.room * l.item
        > h->heap_hi - h->heap_lo)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_HEAP);
    return (l);
}

#endif
