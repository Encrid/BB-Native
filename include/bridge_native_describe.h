/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_DESCRIBE_H
    #define BRIDGE_NATIVE_DESCRIBE_H

    #include <string.h>

    #include "bridge_native_api.h"

static inline uint32_t bridge_native_take(const bridge_api_t *api,
    uint32_t len)
{
    bridge_header_t *h = bridge_native_get_header(api);
    uint32_t used = bridge_native_get_free(h);

    if (used > h->scratch_len || len > h->scratch_len - used)
        return (0);
    h->scratch_used = used + len;
    return (h->scratch + used);
}

static inline uint32_t bridge_native_ask(const bridge_api_t *api,
    bridge_lookup_t *l, uint32_t room)
{
    uint32_t lead = (room + 7u) & ~7u;
    uint32_t at = room > UINT32_MAX - 64u ? 0
        : bridge_native_take(api, lead + (uint32_t)sizeof(*l));

    if (!at)
        return (0);
    l->out = at;
    l->out_len = room;
    memcpy(api->private_base + at + lead, l, sizeof(*l));
    return (api->describe(api, at + lead));
}

static inline const bridge_description_t *bridge_native_describe(
    const bridge_api_t *api, const char *name, uint32_t name_len,
    uint32_t index)
{
    bridge_lookup_t l = { sizeof(bridge_lookup_t), 0, name_len, index, 0,
        0 };
    uint32_t size;

    if (name_len)
        l.name = bridge_native_put(api, name, name_len);
    if (name_len && !l.name)
        return (nullptr);
    size = bridge_native_ask(api, &l, 0);
    if (!size || !bridge_native_ask(api, &l, size))
        return (nullptr);
    return ((const bridge_description_t *)(api->private_base + l.out));
}

static inline const void *bridge_native_get_private(const bridge_api_t *api,
    uint32_t at)
{
    return (api->private_base + at);
}

#endif
