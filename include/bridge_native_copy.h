/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_NATIVE_COPY_H
    #define BRIDGE_NATIVE_COPY_H

    #include <assert.h>
    #include <string.h>

    #include "bridge_native_given.h"

typedef struct {
    void *to;
    uint32_t room;
    uint32_t at;
    uint32_t count;
} bridge_given_copy_t;

static inline uint32_t bridge_native_end_given(const bridge_api_t *api,
    const bridge_given_t *last)
{
    const bridge_given_value_t *item = &last->v;

    if (last->kind == BRIDGE_GIVEN_LIST && last->v.list.count
        && last->item == BRIDGE_GIVEN_TEXT)
        item = (const bridge_given_value_t *)bridge_native_get_private(api,
            last->v.list.at) + (last->v.list.count - 1u);
    if (last->kind == BRIDGE_GIVEN_TEXT || item != &last->v)
        return (item->text.at + item->text.len);
    return (last->key + last->key_len);
}

static inline uint32_t bridge_native_copy_given(const bridge_api_t *api,
    bridge_given_copy_t *c)
{
    uint32_t count = 0;
    const bridge_given_t *list = bridge_native_get_given(api, &count);
    uint32_t size = 0;

    c->at = bridge_native_get_header(api)->settings;
    c->count = 0;
    if (count)
        size = bridge_native_end_given(api, &list[count - 1u]) - c->at;
    if (size && size <= c->room) {
        memcpy(c->to, list, size);
        c->count = count;
    }
    return (size);
}

static inline const void *bridge_native_get_copied(
    const bridge_given_copy_t *c, uint32_t at)
{
    return ((const uint8_t *)c->to + (at - c->at));
}

static inline bool bridge_native_is_copied_key(const bridge_given_copy_t *c,
    const bridge_given_t *g, const char *key, uint32_t key_len)
{
    if (g->key_len != key_len)
        return (false);
    return (!key_len || !memcmp(bridge_native_get_copied(c, g->key), key,
        key_len));
}

static inline const bridge_given_t *bridge_native_find_copied(
    const bridge_given_copy_t *c, const char *key, uint32_t key_len)
{
    const bridge_given_t *list = c->to;

    for (uint32_t i = 0; i < c->count; i++) {
        if (bridge_native_is_copied_key(c, &list[i], key, key_len))
            return (&list[i]);
    }
    return (nullptr);
}

#endif
