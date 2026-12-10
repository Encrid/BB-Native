/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_SHARED_H
    #define BRIDGE_NATIVE_SHARED_H

    #include <string.h>

    #include "bridge_native_cell.h"

static inline bool bridge_native_is_owned(const bridge_api_t *api,
    uint32_t at, uint32_t len)
{
    const bridge_header_t *h = bridge_native_get_header(api);
    uint32_t count = bridge_native_get_own(api, h->owned, 0);
    uint64_t lo;
    uint32_t i = 0;

    while (i < count) {
        lo = bridge_native_get_own(api, h->owned, 1u + 2u * i);
        if (lo <= at && (uint64_t)at + len
            <= lo + bridge_native_get_own(api, h->owned, 2u + 2u * i))
            return (true);
        i++;
    }
    return (false);
}

static inline void bridge_native_copy_to_shared(const bridge_api_t *api,
    uint32_t at, const void *from, uint32_t len)
{
    if (!bridge_native_is_owned(api, at, len))
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_OWNED);
    if (len)
        memcpy(api->shared_base + at, from, len);
}

static inline void bridge_native_copy_from_shared(const bridge_api_t *api,
    void *to, uint32_t at, uint32_t len)
{
    if (!bridge_native_in_arena(api, (bridge_text_t){ at, len }))
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_ARENA);
    if (len)
        memcpy(to, api->shared_base + at, len);
}

#endif
