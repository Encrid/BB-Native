/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_ASK_H
    #define BRIDGE_NATIVE_ASK_H

    #include <string.h>

    #include "bridge_native_describe.h"

typedef struct {
    const char *name;
    uint32_t name_len;
    uint32_t index;
    void *to;
    uint32_t room;
    uint32_t out;
} bridge_ask_t;

static inline uint32_t bridge_native_copy_description(const bridge_api_t *api,
    bridge_ask_t *a)
{
    bridge_header_t *h = bridge_native_get_header(api);
    uint32_t used = h->scratch_used;
    bridge_lookup_t l = { sizeof(bridge_lookup_t), 0, a->name_len, a->index,
        0, a->room };
    uint32_t size;

    if (a->name_len)
        l.name = bridge_native_put(api, a->name, a->name_len);
    a->out = bridge_native_take(api, a->room);
    l.out = a->out;
    if (a->out == 0 || (a->name_len && l.name == 0))
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_SCRATCH);
    size = api->describe(api, bridge_native_put(api, &l, sizeof(l)));
    if (size && size <= a->room)
        memcpy(a->to, api->private_base + a->out, size);
    h->scratch_used = used;
    return (size);
}

static inline uint32_t bridge_native_find(const bridge_api_t *api,
    const char *name, uint32_t name_len, uint32_t index)
{
    bridge_header_t *h = bridge_native_get_header(api);
    uint32_t used = h->scratch_used;
    bridge_lookup_t l = { sizeof(bridge_lookup_t), 0, name_len, index, 0,
        0 };
    uint32_t slot;

    if (name_len)
        l.name = bridge_native_put(api, name, name_len);
    if (name_len && l.name == 0)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_SCRATCH_FIND);
    slot = api->find(api, bridge_native_put(api, &l, sizeof(l)));
    h->scratch_used = used;
    return (slot);
}

static inline uint32_t bridge_native_copy_queued(const bridge_api_t *api,
    void *to, uint32_t room)
{
    bridge_header_t *h = bridge_native_get_header(api);
    uint32_t used = h->scratch_used;
    uint32_t out = bridge_native_take(api, room);
    uint32_t size;

    if (out == 0)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_SCRATCH_QUEUED);
    size = api->queued(api, out, room);
    if (size && size <= room)
        memcpy(to, api->private_base + out, size);
    h->scratch_used = used;
    return (size);
}

static inline const void *bridge_native_get_described(const bridge_ask_t *a,
    uint32_t at)
{
    return ((const uint8_t *)a->to + (at - a->out));
}

#endif
