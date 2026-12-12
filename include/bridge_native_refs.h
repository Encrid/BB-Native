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
    uint32_t len = sizeof(bridge_holders_t);
    uint32_t at = bridge_native_take(api, a->room <= UINT32_MAX - len
        ? a->room + len : UINT32_MAX);
    bridge_holders_t s = { len, a->slot, a->target, at + len, a->room };
    uint32_t count;

    if (at == 0)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_SCRATCH_HOLDERS);
    memcpy(api->private_base + at, &s, len);
    count = api->holders(api, at);
    if (count && count <= a->room / 8u)
        memcpy(a->to, api->private_base + s.out, count * 8u);
    h->scratch_used = used;
    return (count);
}

static inline uint32_t bridge_native_clone(const bridge_api_t *api,
    const uint64_t *from, uint64_t *to, uint32_t count)
{
    bridge_header_t *h = bridge_native_get_header(api);
    uint32_t used = h->scratch_used;
    uint32_t len = sizeof(bridge_clone_t);
    uint32_t at = bridge_native_take(api, count <= (UINT32_MAX - len) / 16u
        ? len + count * 16u : UINT32_MAX);
    bridge_clone_t s = { len, count, at + len, at + len + count * 8u };
    uint32_t made;

    if (at == 0)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_SCRATCH_CLONE);
    memcpy(api->private_base + s.from, from, count * 8u);
    memcpy(api->private_base + at, &s, len);
    made = api->clone(api, at);
    if (made)
        memcpy(to, api->private_base + s.out, made * 8u);
    h->scratch_used = used;
    return (made);
}

#endif
