/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_ITEMS_H
    #define BRIDGE_NATIVE_ITEMS_H

    #include "bridge_native_describe.h"

static inline bridge_items_t bridge_native_put_items(const bridge_api_t *api,
    const void *items, uint32_t count, uint32_t size)
{
    uint64_t bytes = (uint64_t)count * size;
    uint32_t at = bridge_native_put(api, items, bytes <= UINT32_MAX
        ? (uint32_t)bytes : UINT32_MAX);

    if (at == 0)
        bridge_native_fail(api, BRIDGE_NATIVE_CHECK_SCRATCH_LIST);
    return ((bridge_items_t){ at, count });
}

static inline bridge_text_t bridge_native_put_text(const bridge_api_t *api,
    const char *bytes, uint32_t len)
{
    bridge_items_t items = bridge_native_put_items(api, bytes, len, 1);

    return ((bridge_text_t){ items.at, items.count });
}

static inline void bridge_native_resize(const bridge_api_t *api,
    const bridge_resize_t *r)
{
    bridge_header_t *h = bridge_native_get_header(api);
    uint32_t used = h->scratch_used;

    api->resize(api, bridge_native_put(api, r, sizeof(*r)));
    h->scratch_used = used;
}

#endif
