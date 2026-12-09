/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_GIVEN_H
    #define BRIDGE_NATIVE_GIVEN_H

    #include "bridge_native_describe.h"

static inline const bridge_given_t *bridge_native_get_given(
    const bridge_api_t *api, uint32_t *count)
{
    const bridge_header_t *h = bridge_native_get_header(api);

    *count = h->setting_count;
    if (!h->setting_count)
        return (nullptr);
    return ((const bridge_given_t *)(api->private_base + h->settings));
}

static inline bool bridge_native_is_key(const bridge_api_t *api,
    const bridge_given_t *g, const char *key, uint32_t key_len)
{
    if (g->key_len != key_len)
        return (false);
    return (!key_len
        || !memcmp(bridge_native_get_private(api, g->key), key, key_len));
}

static inline const bridge_given_t *bridge_native_find_given(
    const bridge_api_t *api, const char *key, uint32_t key_len)
{
    uint32_t count = 0;
    const bridge_given_t *list = bridge_native_get_given(api, &count);

    for (uint32_t i = 0; i < count; i++) {
        if (bridge_native_is_key(api, &list[i], key, key_len))
            return (&list[i]);
    }
    return (nullptr);
}

#endif
