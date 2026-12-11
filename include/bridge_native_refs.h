/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_REFS_H
    #define BRIDGE_NATIVE_REFS_H

    #include <string.h>

    #include "bridge_native_describe.h"

typedef struct {
    uint32_t slot;
    uint64_t target;
    uint64_t *to;
    uint32_t room;
} bridge_holders_ask_t;

static inline uint32_t bridge_native_copy_holders(const bridge_api_t *api,
    const bridge_holders_ask_t *a)
{
    bridge_header_t *h = bridge_native_get_header(api);
    uint32_t used = h->scratch_used;
    uint32_t out = bridge_native_take(api, a->room);
    bridge_holders_t s = { sizeof(bridge_holders_t), a->slot, a->target, out,
        a->room };
    uint32_t at = bridge_native_put(api, &s, sizeof(s));
    uint32_t count;

    if (out == 0 || at == 0)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_SCRATCH_HOLDERS);
    count = api->holders(api, at);
    if (count && count <= a->room / 8u)
        memcpy(a->to, api->private_base + out, count * 8u);
    h->scratch_used = used;
    return (count);
}

static inline uint32_t bridge_native_clone(const bridge_api_t *api,
    const uint64_t *from, uint64_t *to, uint32_t count)
{
    bridge_header_t *h = bridge_native_get_header(api);
    uint32_t used = h->scratch_used;
    uint32_t bytes = count <= UINT32_MAX / 8u ? count * 8u : UINT32_MAX;
    bridge_clone_t s = { sizeof(bridge_clone_t), count,
        bridge_native_put(api, from, bytes), bridge_native_take(api, bytes) };
    uint32_t at = bridge_native_put(api, &s, sizeof(s));
    uint32_t made;

    if (s.from == 0 || s.out == 0 || at == 0)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_SCRATCH_CLONE);
    made = api->clone(api, at);
    if (made && made <= count)
        memcpy(to, api->private_base + s.out, made * 8u);
    h->scratch_used = used;
    return (made);
}

#endif
